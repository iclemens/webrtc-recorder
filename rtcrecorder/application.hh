#ifndef __APPLICATION_HH__
#define __APPLICATION_HH__
#pragma once

#include <stdexcept>

#include "webrtc/webrtc.hh"

#include <activemq/library/ActiveMQCPP.h>
#include <activemq/core/ActiveMQConnectionFactory.h>

#include "mq_request_handler.hh"
#include "mq_response_handler.hh"
#include "mq_exception_handler.hh"
#include "ping.hh"

class Application
{
  private:
    std::unique_ptr<rtc::Thread> signalling_thread;
    std::unique_ptr<rtc::Thread> worker_thread;
    std::unique_ptr<rtc::Thread> network_thread;

    rtc::scoped_refptr<webrtc::PeerConnectionFactoryInterface> peer_connection_factory;
    rtc::scoped_refptr<webrtc::AudioDeviceModule> _audioDeviceModule;

    // Directories
    std::string _logDirectory;
    std::string _dataDirectory;

    // Broker configuration
    std::string _brokerURI;
    std::string _brokerUsername;
    std::string _brokerPassword;

    // Queue names
    std::string _queueRequest;
    std::string _queueResponse;

    // STUN/TURN configuration
    std::string _stun_uri;
    std::string _turn_uri;
    std::string _turn_username;
    std::string _turn_password;

    // Keys
    std::vector<std::string> _keys;

    std::unique_ptr<cms::ConnectionFactory> _connectionFactory;
    std::shared_ptr<cms::Connection> _connection;
    std::shared_ptr<cms::Session> _session;

    std::shared_ptr<cms::MessageConsumer> _consumer;
    std::shared_ptr<cms::MessageProducer> _producer;

    std::shared_ptr<webrtc::TaskQueueFactory> _taskQueueFactory;

    std::shared_ptr<ConnectionManager> _connectionManager;
    std::shared_ptr<MQExceptionHandler> _exceptionHandler;
    std::shared_ptr<MQRequestHandler> _requestHandler;
    std::shared_ptr<MQResponseHandler> _responseHandler;
    std::shared_ptr<PingHandler> _pingHandler;

    void initializeWebRTC();

  public:

    Application();

    /**
     * Sets the address of the message broker
     * @param brokerURI the address of the ActiveMQ broker
     * @param brokerUsername the username
     * @param brokerPassword the password
     */
    void setBroker(std::string& brokerURI, std::string& brokerUsername, std::string& brokerPassword);

    /**
     * Set data and log directories
     */
    void setDirectories(std::string& dataDirectory, std::string& logDirectory);

    /**
     * Sets the names of the message queues.
     */
    void setRequestQueue(std::string& requestQueue);
    void setResponseQueue(std::string& responseQueue);

    /**
     * Set STUN and TURN Servers
     */
    void setStunServer(std::string& uri);
    void setTurnServer(std::string& uri, std::string& username, std::string& password);

    /**
     * Set keys
     */
    void setKeys(std::vector<std::string>& keys);

    /**
     * Start he WebRTC recorder.
     */
    void start();


    /**
     * Stop the WebRTC recorder.
     * @param finishCurrentRecordings wait for current recordings to finish if true, otherwise abort them.
     */
    void stop(bool finishCurrentRecordings);


    /**
     * Returns whether there are any currently open connections.
     * @returns True if there are open connections.
     */
    bool hasOpenConnections();


    /**
     * Returns whether the recording application has stopped.
     * @returns True if the application is stopped, false if not.
     */
    bool hasStopped();
};

#endif
