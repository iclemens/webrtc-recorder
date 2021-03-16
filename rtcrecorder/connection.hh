/**
 * WebRTC Recording Server
 *
 * Copyright 2015-2016 Ivar Clemens
 * Copyright 2016 Mind-Trace
 */
#ifndef __CONNECTION_H__
#define __CONNECTION_H__
#pragma once

#include "webrtc/webrtc.hh"
#include "webrtc/webrtc_recorder.hh"
#include "datafile.hh"

#include <map>
#include <iostream>
#include <fstream>


class ConnectionManager;
class Connection;


class AbstractConnectionEventHandler
{
  public:
    virtual ~AbstractConnectionEventHandler() { }

    virtual void onReady(Connection *connection) = 0;
    virtual void onIce(Connection *connection, std::string sdp_mid, int sdp_mline_index, std::string sdp) = 0;
    virtual void onAnswer(Connection *connection, std::string answer) = 0;
    virtual void onError(Connection* connection, std::string error) = 0;
};


class Connection : public webrtc::PeerConnectionObserver,
                   public webrtc::CreateSessionDescriptionObserver
{
  private:
    rtc::scoped_refptr<webrtc::PeerConnectionInterface> _peer_connection;

    std::ofstream _log;

    std::string _id;

    std::string _recfilename;
    std::string _logfilename;

    uint64_t _timeStarted;
    int _readyRetryCount;

    std::string _lastSignalingStatus;
    uint64_t _timeLastSignalingChange;

    std::string _lastIceStatus;
    uint64_t _timeLastIceChange;

    std::shared_ptr<AbstractConnectionEventHandler> _eventHandler;

    webrtc_recorder* _recorder;
    rtc::scoped_refptr<webrtc::MediaStreamInterface> _stream;

  public:
    Connection(
        std::string id, std::string filename, std::string logfilename, Datafile datafile,
        std::string clientId, std::string groupId,
        webrtc::PeerConnectionInterface::RTCConfiguration config,
        rtc::scoped_refptr<webrtc::PeerConnectionFactoryInterface> peer_connection_factory,
        std::shared_ptr<AbstractConnectionEventHandler> eventHandler);

    ~Connection();

    std::string clientId;
    std::string groupId;

    Datafile datafile;

    bool is_active();
    Json::Value get_status();
    bool is_finished();

    bool add_offer(std::string offer);
    bool add_ice_candidate(std::string id, int lineIndex, std::string candidate);

    // For PeerConnectionObserver
    virtual void OnSignalingChange(webrtc::PeerConnectionInterface::SignalingState new_state);
    void OnAddTrack(
      rtc::scoped_refptr<webrtc::RtpReceiverInterface> receiver,
      const std::vector<rtc::scoped_refptr<webrtc::MediaStreamInterface>>&streams);
    void OnRemoveTrack(rtc::scoped_refptr<webrtc::RtpReceiverInterface> receiver);

    virtual void OnDataChannel(rtc::scoped_refptr<webrtc::DataChannelInterface> data_channel);
    virtual void OnRenegotiationNeeded();
    virtual void OnIceConnectionChange(webrtc::PeerConnectionInterface::IceConnectionState new_state);
    virtual void OnIceGatheringChange(webrtc::PeerConnectionInterface::IceGatheringState new_state);
    virtual void OnIceCandidate(const webrtc::IceCandidateInterface* candidate);
    virtual void OnIceComplete();
    virtual void OnIceConnectionReceivingChange(bool receiving);
    virtual void OnError();

    // For CreateSessionDescriptionObserver
    virtual void OnSuccess(webrtc::SessionDescriptionInterface* desc);
    //virtual void OnFailure(const std::string& error);
    virtual void OnFailure(webrtc::RTCError error);

    void OnSetLocalDescriptionSuccess();
    void OnSetLocalDescriptionFailure(const std::string& error);

    void OnSetRemoteDescriptionSuccess();
    void OnSetRemoteDescriptionFailure(const std::string& error);

    virtual void AddRef() const { return; }
    virtual rtc::RefCountReleaseStatus Release() const { return rtc::RefCountReleaseStatus::kOtherRefsRemained; }
};


#endif
