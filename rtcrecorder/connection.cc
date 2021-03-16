#include "connection.hh"
#include "connection_manager.hh"
#include "connection_observers.hh"

#include "time.hh"

#include <new>
#include <stdexcept>

/**
 * Create a new connection and initialize the recorder
 * 
 * id - MQRequest.connectionId
 * filename
 * datafile
 * clientId - MQRequest.clientId
 * groupId - MQRequest.groupId
 * ...
 */
Connection::Connection(
    std::string id, std::string recfilename, std::string logfilename, Datafile datafile,
    std::string clientId, std::string groupId,
    webrtc::PeerConnectionInterface::RTCConfiguration config,
    rtc::scoped_refptr<webrtc::PeerConnectionFactoryInterface> peer_connection_factory,
    std::shared_ptr<AbstractConnectionEventHandler> eventHandler)
    : _id(id), _recfilename(recfilename), _logfilename(logfilename),
       _eventHandler(eventHandler), clientId(clientId),
       groupId(groupId), datafile(datafile)
{
    _timeStarted = get_timestamp();
    _readyRetryCount = 0;

    _lastSignalingStatus = "";

    std::cerr << "Opening log file: " << logfilename << std::endl;
    try {
        _log.rdbuf()->pubsetbuf(0, 0);
        _log.open(logfilename + ".part");
    } catch(...) {
        std::cerr << "Could not open logfile: " << logfilename << std::endl;
    }

    _log << "Filename: " << recfilename << std::endl;
    _log << "Bucket: " << datafile.bucket << std::endl;
    _log << "Key: " << datafile.key << std::endl;
    _log << "Name: " << datafile.name << std::endl;
    _log << "Format: " << datafile.format << std::endl;
    _log << "SessionUuid: " << datafile.sessionId << std::endl;
    _log << "DatafileUuid: " << datafile.datafileId << std::endl;

    _log << "Creating peer connection" << std::endl;
    _peer_connection = peer_connection_factory->CreatePeerConnection(config,
        NULL,  // port_allocator
        NULL,  // cert_generator
        this); // observer

    // Update state variables
    this->OnSignalingChange(_peer_connection->signaling_state());
    this->OnIceConnectionChange(_peer_connection->ice_connection_state());

    // Start recorder
    _log << "Starting recorder" << std::endl;
    try {
        _recorder = new webrtc_recorder(recfilename + ".part", _log);

        if(_recorder == NULL) {
            _log << "Could not initialize the WebRTC recorder" << std::endl;
            _eventHandler->onError(this, "Could not initialize the recorder.");
            return;
        }

        _log << "Sending ready signal to client" << std::endl;
        _eventHandler->onReady(this);
    } catch(std::bad_alloc &ba) {
        _log << "Could not initialize the WebRTC recorder" << std::endl;
        _eventHandler->onError(this, "Could not initialize the recorder.");
    }
}

Connection::~Connection()
{
    _log << "Deleting connection" << std::endl;
    _peer_connection = NULL;

    if (_recorder) {
        delete (_recorder);
    }

    // Remove ".part" from recording filename
    std::string recfilepart = _recfilename + ".part";
    if(rename(recfilepart.c_str(), _recfilename.c_str()) != 0 && _log.is_open()) {
        _log << "Could not rename recording filename." << std::endl;
    };

    if (_log.is_open()) {
        _log.close();
    }

    // Remove ".part" from log filename
    std::string logfilepart = _logfilename + ".part";   
    if(rename(logfilepart.c_str(), _logfilename.c_str()) != 0) {
        std::cerr << "Could not rename log filename." << std::endl;
    }
}

Json::Value Connection::get_status()
{
    Json::Value status;
    status["id"] = _id;
    status["bucket"] = datafile.bucket;
    status["key"] = datafile.key;
    status["sessionUuid"] = datafile.sessionId;
    status["datafileUuid"] = datafile.datafileId;
    status["timeStarted"] = _timeStarted;
    status["status"] = _lastSignalingStatus;
    status["statusIce"] = _lastIceStatus;
    status["timeStatus"] = _timeLastSignalingChange;
    status["timeIceStatus"] = _timeLastIceChange;

    return status;
}

/**
 * Returns true if the session is currently active or might become active.
 */
bool Connection::is_active()
{
    if(_peer_connection == NULL)
        return false;

    if (_peer_connection->signaling_state() == webrtc::PeerConnectionInterface::SignalingState::kClosed)
        return false;

    if (_peer_connection->ice_connection_state() == webrtc::PeerConnectionInterface::IceConnectionState::kIceConnectionClosed ||
        _peer_connection->ice_connection_state() == webrtc::PeerConnectionInterface::IceConnectionState::kIceConnectionFailed)
        return false;
    
    return true;
}

/**
 * Returns true if the recorder has finished, indicating that it can
 * be removed.
 */
bool Connection::is_finished()
{
    return _recorder == NULL;
}

/**
 * Set description obtained from client.
 */
bool Connection::add_offer(const std::string offer)
{
    const std::string type = "offer";

    /* Parse SDP from offer */
    webrtc::SdpParseError error;
    webrtc::SessionDescriptionInterface* session_description = webrtc::CreateSessionDescription(type, offer, &error);

    if (!session_description) {
        _log << "Can't parse received session description message. "
             << "SdpParseError was: " << error.description << std::endl;
        return false;
    }

    /* Only add if peer_connection is set */
    if (_peer_connection == NULL) {
        _log << "Cannot set remote description, peer connection is NULL" << std::endl;
        return false;
    }

    /* Set remote description (offer) */
    _log << "Setting remote description" << std::endl;
    _peer_connection->SetRemoteDescription(SetRemoteDescriptionObserver::Create(this), session_description);

    return true;
}

/**
 * Add ICE candidate received from client.
 */
bool Connection::add_ice_candidate(std::string id, int lineIndex, std::string candidate)
{
    webrtc::SdpParseError error;
    std::unique_ptr<webrtc::IceCandidateInterface> ice_candidate(
        webrtc::CreateIceCandidate(id, lineIndex, candidate, &error));

    if (!ice_candidate.get()) {
        _log << "Can't parse received candidate message. "
             << "SdpParseError was: " << error.description << std::endl;
        return false;
    }

    if (_peer_connection == NULL) {
        _log << "Cannot add ICE candidate, peer connection is NULL" << std::endl;
        return false;
    }

    if (!_peer_connection->AddIceCandidate(ice_candidate.get())) {
        _log << "Failed to apply the received candidate" << std::endl;
        return false;
    }

    return true;
}

/******************************
 * For PeerConnectionObserver *
 ******************************/

/**
 *
 */
void Connection::OnSignalingChange(webrtc::PeerConnectionInterface::SignalingState new_state)
{    
    switch (new_state) {
    case webrtc::PeerConnectionInterface::SignalingState::kStable:
        _lastSignalingStatus = "Stable";
        break;
    case webrtc::PeerConnectionInterface::SignalingState::kHaveLocalOffer:
        _lastSignalingStatus = "HaveLocalOffer";
        break;
    case webrtc::PeerConnectionInterface::SignalingState::kHaveLocalPrAnswer:
        _lastSignalingStatus = "HaveLocalPrAnswer";
        break;
    case webrtc::PeerConnectionInterface::SignalingState::kHaveRemoteOffer:
        _lastSignalingStatus = "HaveRemoteOffer";
        break;
    case webrtc::PeerConnectionInterface::SignalingState::kHaveRemotePrAnswer:
        _lastSignalingStatus = "HaveRemotePrAnswer";
        break;
    case webrtc::PeerConnectionInterface::SignalingState::kClosed:
        _lastSignalingStatus = "Closed";
        break;
    default:
        _lastSignalingStatus = "?";
    }

    _timeLastSignalingChange = get_timestamp();
    _log << "OnSignalingChange(" << _lastSignalingStatus << ")" << std::endl;
}


void Connection::OnAddTrack(
    rtc::scoped_refptr<webrtc::RtpReceiverInterface> receiver,
    const std::vector<rtc::scoped_refptr<webrtc::MediaStreamInterface>>&streams)
{
    if (_recorder == NULL)
        throw std::runtime_error("Recorder is NULL");

    webrtc::MediaStreamTrackInterface* track = receiver->track().release();

    if(track->kind() == webrtc::MediaStreamTrackInterface::kVideoKind) {
        _log << "OnAddTrack(): Adding " << receiver->id() << std::endl;
       
        auto* video_track = static_cast<webrtc::VideoTrackInterface*>(track);
        video_track->AddOrUpdateSink(_recorder, rtc::VideoSinkWants());        
    } else {
        _log << "OnAddTrack(): Only video tracks are supported." << std::endl;
    }
    
    track->Release();
}

void Connection::OnRemoveTrack(rtc::scoped_refptr<webrtc::RtpReceiverInterface> receiver)
{
    _log << "OnRemoveTrack(): " << receiver->id() << std::endl;

    webrtc::MediaStreamTrackInterface* track = receiver->track().release();

    if(track->kind() == webrtc::MediaStreamTrackInterface::kVideoKind) {      
        auto* video_track = static_cast<webrtc::VideoTrackInterface*>(track);
        video_track->RemoveSink(_recorder);
    }
    
    track->Release();
}

void Connection::OnDataChannel(rtc::scoped_refptr<webrtc::DataChannelInterface> data_channel) {}

void Connection::OnRenegotiationNeeded()
{
    _log << "OnRenegotiationNeeded()" << std::endl;
}

void Connection::OnIceConnectionChange(webrtc::PeerConnectionInterface::IceConnectionState new_state)
{
    // Add connection mutex?

    switch (new_state) {
    case webrtc::PeerConnectionInterface::IceConnectionState::kIceConnectionNew:
        _lastIceStatus = "New";
        break;
    case webrtc::PeerConnectionInterface::IceConnectionState::kIceConnectionChecking:
        _lastIceStatus = "Checking";
        break;
    case webrtc::PeerConnectionInterface::IceConnectionState::kIceConnectionConnected:
        _lastIceStatus = "Connected";
        break;
    case webrtc::PeerConnectionInterface::IceConnectionState::kIceConnectionCompleted:
        _lastIceStatus = "Completed";
        break;
    case webrtc::PeerConnectionInterface::IceConnectionState::kIceConnectionFailed:
        _lastIceStatus = "Failed";
        break;
    case webrtc::PeerConnectionInterface::IceConnectionState::kIceConnectionDisconnected:
        _lastIceStatus = "Disconnected";
        break;
    case webrtc::PeerConnectionInterface::IceConnectionState::kIceConnectionClosed:
        _lastIceStatus = "Closed";
        break;
    case webrtc::PeerConnectionInterface::IceConnectionState::kIceConnectionMax:
        _lastIceStatus = "Max";      
        break;
    default:
        _lastIceStatus = "?";
    }

    _log << "OnIceConnectionChange(" << _lastIceStatus << ")" << std::endl;
    _timeLastIceChange = get_timestamp();

    /* Terminate recording and clean up connection */
    if (new_state == webrtc::PeerConnectionInterface::IceConnectionState::kIceConnectionClosed ||
        new_state == webrtc::PeerConnectionInterface::IceConnectionState::kIceConnectionFailed) {

        if (_recorder == NULL) {
            _log << "WebRTC recorder was NULL when trying to close connection" << std::endl;
            return;
        }

        // Remove sink from track
        if (_stream != NULL) {
            _log << "Removing sink from track" << std::endl;
            webrtc::VideoTrackVector tracks = _stream->GetVideoTracks();

            if (!tracks.empty()) {
                webrtc::VideoTrackInterface* track = tracks[0];
                track->RemoveSink(_recorder);
            }
            
            _stream = NULL;
        } else {
            _log << "No stream found, not removing sink" << std::endl;
        }

        _recorder->close_file();

        delete(_recorder);
        _recorder = NULL;
    }
}

void Connection::OnIceGatheringChange(webrtc::PeerConnectionInterface::IceGatheringState new_state) {}

void Connection::OnIceCandidate(const webrtc::IceCandidateInterface* candidate)
{
    _log << "OnIceCandidate()" << std::endl;
    std::string sdp;
    candidate->ToString(&sdp);

    _eventHandler->onIce(this, candidate->sdp_mid(), candidate->sdp_mline_index(), sdp);
}

void Connection::OnIceComplete() {}
void Connection::OnIceConnectionReceivingChange(bool receiving) {}


/**
 * CreateSessionDescriptionObserver
 */
void Connection::OnSuccess(webrtc::SessionDescriptionInterface* desc)
{
    if(desc == NULL) {
        _log << "Could not create session description" << std::endl;
        _eventHandler->onError(this, "Could not setup connection");
        return;
    }

    _log << "SetLocalDescription()" << std::endl;
    _peer_connection->SetLocalDescription(SetLocalDescriptionObserver::Create(this), desc);

    std::string sdp;
    desc->ToString(&sdp);

    _eventHandler->onAnswer(this, sdp);
}

void Connection::OnSetLocalDescriptionSuccess()
{

}

void Connection::OnSetRemoteDescriptionSuccess()
{
    _peer_connection->CreateAnswer(this, webrtc::PeerConnectionInterface::RTCOfferAnswerOptions());
}


/*****************
 * Handle errors *
 *****************/


void Connection::OnError()
{
    _log << "An error occured in PeerConnection" << std::endl;
    _eventHandler->onError(this, "Could not setup connection");
}

void Connection::OnFailure(webrtc::RTCError error)
{
    _log << "Could not create session description: " << error.message() << std::endl;
    _eventHandler->onError(this, "Could not setup connection");
}

void Connection::OnSetLocalDescriptionFailure(const std::string& error)
{
    _log << "Could not set local description: " << error << std::endl;
    _eventHandler->onError(this, "Could not setup connection");
}

void Connection::OnSetRemoteDescriptionFailure(const std::string& error)
{
    _log << "Could not set remote description: " << error << std::endl;
    _eventHandler->onError(this, "Could not setup connection");
}
