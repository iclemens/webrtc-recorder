#include "mq_request_handler.hh"
#include "datafile.hh"

#include <stdexcept>
#include <iostream>


Datafile datafileFromToken(Json::Value token)
{
    Datafile datafile;

    datafile.bucket       = token.get("bucket", "").asString();
    datafile.key          = token.get("key", "").asString();
    datafile.name         = token.get("name", "").asString();
    datafile.format       = token.get("format", "").asString();
    datafile.sessionId    = token.get("session_uuid", "").asString();
    datafile.datafileId   = token.get("datafile_uuid", "").asString();

    return datafile;
}


MQRequestHandler::MQRequestHandler(std::shared_ptr<ConnectionManager> connectionManager, std::vector<std::string>& keys) : _connectionManager(connectionManager), _keys(keys)
{
}

void MQRequestHandler::setPingHandler(std::shared_ptr<PingHandler> pingHandler)
{
    _pingHandler = pingHandler;
}

void MQRequestHandler::handleInit(MQRequest request)
{
    std::string id = request.connectionId;
    Json::Value& details = request.details;

    Datafile datafile = datafileFromToken(request.token.payload);

    std::cerr << "Creating peer connection for ID " << id << std::endl;
    std::unique_ptr<Connection>& connection = _connectionManager->createConnection(id, datafile, request.clientId, request.groupId);
}

void MQRequestHandler::handleOffer(MQRequest request)
{
    std::string id = request.connectionId;
    Json::Value& details = request.details;

    if(!details.isMember("sdp"))
        throw std::runtime_error("offer field does not exist");

    std::string offer = details.get("sdp", "").asString();

    if(!(*_connectionManager)[id]->add_offer(offer))
        throw std::runtime_error("webrtc_peer_connection refused offer");
}

void MQRequestHandler::handleIce(MQRequest request)
{
    std::string id = request.connectionId;
    Json::Value& details = request.details;

    if(!details.isMember("sdpMid"))
        throw std::runtime_error("ice candidate must contain 'sdpMid' field");
    if(!details.isMember("sdpMLineIndex"))
        throw std::runtime_error("ice candidate must contain 'sdpMLineIndex' field");
    if(!details.isMember("candidate"))
        throw std::runtime_error("ice candidate must contain 'candidate' fields");

    std::string cid = details.get("sdpMid", "").asString();
    int idx = std::stoi(details.get("sdpMLineIndex", "0").asString());
    std::string candidate = details.get("candidate", "").asString();

    if(!(*_connectionManager)[id]->add_ice_candidate(cid, idx, candidate))
        throw std::runtime_error("webrtc_peer_connection refused ice candidate");
}

void MQRequestHandler::handlePing(MQRequest request)
{
    if(_pingHandler) {
        _pingHandler->handlePing(request.timestamp);
    }
}

/**
* Forwards WebRTCRequests to the appropriate connection.
*/
void MQRequestHandler::handleMessage(MQRequest request)
{
    std::string id = request.clientId + "|" + request.groupId;
    request.connectionId = id;

    Json::Value& details = request.details;

    if(!details.isMember("type")) {
        throw std::runtime_error("message must contain 'type' field");
    }

    // Copy timestamp from original message, use 0 if not possible.
    if(details.isMember("timestamp")) {
        try {
            request.timestamp = details.get("timestamp", "0").asUInt64();
        } catch(...) {
            request.timestamp = 0;
        }
    } else {
        request.timestamp = 0;
    }

    // Handle message
    std::string type = details.get("type", "").asString();

    if(type.compare("ping") != 0)
        std::cerr << "Handling message [" << type << "] for [" << id << "]" << std::endl;

    if(type.compare("init") == 0)
        handleInit(request);

    if(type.compare("offer") == 0)
        handleOffer(request);

    if(type.compare("ice") == 0)
        handleIce(request);

    if(type.compare("ping") == 0)
        handlePing(request);
}


/**
 * Preprocesses a TextMessage into a WebRTCRequest
 */
void MQRequestHandler::onMessage(const cms::Message* message)
{
    const cms::TextMessage* textMessage = dynamic_cast<const cms::TextMessage*> (message);

    if(textMessage == NULL) {
        std::cerr << "onMessage(): non-text message received, rejecting" << std::endl;
        return;
    }

    try {
        MQRequest request;

        request.groupId = message->getStringProperty("JMXGroupId");
        request.clientId = message->getStringProperty("MTClientId");

        std::string text = textMessage->getText();

        Json::Reader reader;
        if(!reader.parse(text, request.details))
            throw new std::runtime_error("message must be a valid JSON object");

        if(!request.details.isObject())
            throw new std::runtime_error("message must contain a valid JSON object");

        if(!request.details.isMember("token"))
            throw new std::runtime_error("message must contain 'token' field");
        
        //
        request.token = decodeJwtToken(request.details.get("token", "").asString(), _keys, "SHA256");

        handleMessage(request);
    } catch(cms::CMSException e) {
        std::cerr << "onMessage: jms header field is missing, rejecting" << std::endl;
    } catch(cms::MessageFormatException e) {
        std::cerr << "onMessage: jms header field has wrong type, rejecting" << e.what() << std::endl;
    } catch(InvalidAlgorithmException e) {
        std::cerr << "onMessage: jwt algorithm is unknown, rejecting" << std::endl;
    } catch(InvalidTokenException e) { 
        std::cerr << "onMessage: jwt token is invalid, rejecting" << std::endl;
    } catch(std::runtime_error e) {
        std::cerr << "onMessage: runtime error: " << e.what() << ", rejecting" << std::endl;
    } catch(const std::exception& e) {
        std::cerr << "onMessage: caught exception: " << e.what() << std::endl;
    } catch(...) {
        std::cerr << "onMessage: unknown exception thrown" << std::endl;
    }

    std::cerr.flush();
}
