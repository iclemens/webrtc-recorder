#include "application.hh"

#include "api/task_queue/default_task_queue_factory.h"

Application::Application()
{
    CRYPTO_library_init();
    initializeWebRTC();
    activemq::library::ActiveMQCPP::initializeLibrary();

    rtc::InitializeSSL();

    _queueRequest = "webrtc.request";
    _queueResponse = "webrtc.response";

    _stun_uri = "stun:stun.l.google.com:19302";
    _turn_uri = "turn:turn.example.com:3478";
    _turn_username = "webrtc";
    _turn_password = ""; // must be set via Application::setTurnServer()
}

void Application::initializeWebRTC()
{
    #ifdef _DEBUG
    rtc::LogMessage::LogToDebug(rtc::LS_INFO);
    rtc::LogMessage::SetLogToStderr(true);
    #endif

    std::cerr << "Setting up network thread." << std::endl << std::flush;
    this->network_thread = rtc::Thread::CreateWithSocketServer();
    this->network_thread->SetName("network_thread", nullptr);
    this->network_thread->Start();

    std::cerr << "Setting up worker thread." << std::endl << std::flush;
    this->worker_thread = rtc::Thread::Create();
    this->worker_thread->SetName("worker_thread", nullptr);
    this->worker_thread->Start();

    std::cerr << "Setting up signalling thread." << std::endl << std::flush;
    this->signalling_thread = rtc::Thread::Create();
    this->signalling_thread->SetName("signalling_thread", nullptr);
    this->signalling_thread->Start();

    std::cerr << "Setting up task queue factory." << std::endl;
    this->_taskQueueFactory = webrtc::CreateDefaultTaskQueueFactory();

    std::cerr << "Setting up ADM." << std::endl;
    const webrtc::AudioDeviceModule::AudioLayer audioLayer = webrtc::AudioDeviceModule::kDummyAudio;
    _audioDeviceModule = webrtc::AudioDeviceModule::Create(audioLayer, this->_taskQueueFactory.get());

    std::cerr << "Setting up peer connection factory." << std::endl;
    peer_connection_factory = webrtc::CreatePeerConnectionFactory(
        network_thread.get(), worker_thread.get(), signalling_thread.get(),
        _audioDeviceModule, // default_adm
        webrtc::CreateBuiltinAudioEncoderFactory(), // audio_encoder_factory
        webrtc::CreateBuiltinAudioDecoderFactory(), // audio_decoder_factory
        webrtc::CreateBuiltinVideoEncoderFactory(),
        webrtc::CreateBuiltinVideoDecoderFactory(),
        nullptr,
        nullptr);

    if (!peer_connection_factory.get())
        throw std::runtime_error("failed to initialize PeerConnectionFactory");
}


void Application::setBroker(std::string& brokerURI, std::string& brokerUsername, std::string& brokerPassword)
{
    _brokerURI = brokerURI;
    _brokerUsername = brokerUsername;
    _brokerPassword = brokerPassword;
}

void Application::setResponseQueue(std::string& responseQueue)
{
    _queueResponse = responseQueue;
}

void Application::setRequestQueue(std::string& requestQueue)
{
    _queueRequest = requestQueue;
}

void Application::setStunServer(std::string& uri)
{
    _stun_uri = uri;
}

void Application::setTurnServer(std::string& uri, std::string& username, std::string& password)
{
    _turn_uri = uri;
    _turn_username = username;
    _turn_password = password;
}

void Application::setKeys(std::vector<std::string>& keys)
{
    _keys = keys;
}

void Application::setDirectories(std::string& dataDirectory, std::string& logDirectory)
{
    _dataDirectory = dataDirectory;
    _logDirectory = logDirectory;

    if(_dataDirectory == _logDirectory) {
        throw std::runtime_error("Data and log directories must be different.");
    }
}

void Application::start()
{
    /**
     * Connect to ActiveMQ
     */
    _connectionFactory = std::unique_ptr<cms::ConnectionFactory>(cms::ConnectionFactory::createCMSConnectionFactory(_brokerURI));

    _connection = std::shared_ptr<cms::Connection>(_connectionFactory->createConnection(_brokerUsername, _brokerPassword));

    _exceptionHandler = std::make_shared<MQExceptionHandler>();
    _connection->setExceptionListener(_exceptionHandler.get());
    _connection->start();

    _session = std::shared_ptr<cms::Session>(_connection->createSession(cms::Session::AUTO_ACKNOWLEDGE));


    /**
     * Setup response queue
     */
    std::cerr << "Connecting to response queue: " << _queueResponse << std::endl;
    auto responseDestination = _session->createQueue(_queueResponse);
    _producer = std::shared_ptr<cms::MessageProducer>(_session->createProducer(responseDestination));
    _producer->setDeliveryMode(cms::DeliveryMode::NON_PERSISTENT);
    delete responseDestination;

    /**
     * Setup response handler
     */
    _responseHandler = std::make_shared<MQResponseHandler>(_session, _producer);


    /**
     * Setup connection manager
     */
    std::cerr << "Creating connection manager" << std::endl;
    _connectionManager = std::make_shared<ConnectionManager>(_responseHandler, peer_connection_factory, _dataDirectory, _logDirectory);
    _connectionManager->addStunServer(_stun_uri);
    _connectionManager->addTurnServer(_turn_uri, _turn_username, _turn_password);

    /**
     * Setup request handler
     */
    std::cerr << "Connecting to request queue: " << _queueRequest << std::endl;
    auto requestDestination = _session->createQueue(_queueRequest);
    _consumer = std::shared_ptr<cms::MessageConsumer>(_session->createConsumer(requestDestination));
    delete requestDestination;

    _requestHandler = std::make_shared<MQRequestHandler>(_connectionManager, _keys);
    _consumer->setMessageListener( _requestHandler.get());

    /**
     * Register
     */
    std::cerr << "Registering ping handler" << std::endl;
    _pingHandler = std::make_shared<PingHandler>(_connectionManager, _responseHandler, _dataDirectory);
    _requestHandler->setPingHandler(_pingHandler);    
}


void Application::stop(bool finishCurrentRecordings)
{
}


bool Application::hasOpenConnections()
{
    return true;
}


bool Application::hasStopped()
{
    return false;
}
