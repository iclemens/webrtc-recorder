/**
 * WebRTC Recording Server
 *
 * Copyright 2015-2016 Ivar Clemens
 * Copyright 2016 Mind-Trace
 */
#ifndef __CONNECTION_MANAGER_H__
#define __CONNECTION_MANAGER_H__
#pragma once

#include "connection.hh"
#include "webrtc/webrtc.hh"
#include "datafile.hh"

class ConnectionManager
{
  private:
    webrtc::PeerConnectionInterface::RTCConfiguration _config;
    std::map<std::string, std::unique_ptr<Connection> > _connections;
    std::shared_ptr<AbstractConnectionEventHandler> _eventHandler;

    rtc::scoped_refptr<webrtc::PeerConnectionFactoryInterface> _peer_connection_factory;

    std::string _logDirectory;
    std::string _dataDirectory;

    std::string buildDataFilename(Datafile datafile);
    std::string buildLogFilename(Datafile datafile);

    void sweep();

  public:
    ConnectionManager(
      std::shared_ptr<AbstractConnectionEventHandler> eventHandler,
      rtc::scoped_refptr<webrtc::PeerConnectionFactoryInterface> peer_connection_factory,
      std::string dataDirectory,
      std::string logDirectory);
    ~ConnectionManager();

    void addStunServer(std::string uri);
    void addTurnServer(std::string uri, std::string username, std::string password);

    std::unique_ptr<Connection>& createConnection(std::string id, Datafile datafile, std::string clientId, std::string groupId);
    void destroyConnection(std::string id);

    int count();

    std::unique_ptr<Connection>& operator[](std::string id);

    Json::Value get_status();
};

#endif
