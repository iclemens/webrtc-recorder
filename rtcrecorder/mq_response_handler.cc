#include "mq_response_handler.hh"

MQResponseHandler::MQResponseHandler(
    std::shared_ptr<cms::Session> session, 
    std::shared_ptr<cms::MessageProducer> producer):
    _session(session), _producer(producer)
{
}

void MQResponseHandler::sendMessage(Connection* connection, std::string reply)
{
    std::unique_ptr<cms::TextMessage> message(_session->createTextMessage(reply));
    std::cerr << "Sending reply to: " << connection->clientId << std::endl;
    message->setStringProperty("MTClientId", connection->clientId);
    message->setStringProperty("JMXGroupId", connection->groupId);

    _producer->send(message.get());
}

void MQResponseHandler::sendManagementMessage(Json::Value msg)
{
    std::stringstream ss;
    ss << msg;

    std::string reply = ss.str();

    std::unique_ptr<cms::TextMessage> message(_session->createTextMessage(reply));

    message->setStringProperty("MTClientId", "management");
    message->setStringProperty("JMXGroupId", "management");

    _producer->send(message.get());
}

void MQResponseHandler::sendMessage(Connection* connection, Json::Value reply)
{
    std::stringstream ss;
    ss << reply;

    sendMessage(connection, ss.str());
}


void MQResponseHandler::onReady(Connection *connection)
{
    Json::Value message;
    message["type"] = "ready";

    sendMessage(connection, message);
}


void MQResponseHandler::onError(Connection* connection, std::string error)
{
    Json::Value message;
    message["type"] = "error";
    message["error"] = error;

    sendMessage(connection, message);
}


void MQResponseHandler::onIce(Connection *connection, std::string sdp_mid, int sdp_mline_index, std::string sdp)
{
    Json::Value message;
    message["type"] = "ice";
    message["sdpMid"] = sdp_mid;
    message["sdpMLineIndex"] = sdp_mline_index;
    message["candidate"] = sdp;

    sendMessage(connection, message);
}

void MQResponseHandler::onAnswer(Connection *connection, std::string answer)
{
    Json::Value message;
    message["type"] = "answer";
    message["sdp"] = answer;

    sendMessage(connection, message);
}
