/**
 * WebRTC Recording Server
 *
 * Copyright 2015-2018 Ivar Clemens
 * Copyright 2016 Mind-Trace
 */

#include "application.hh"
#include "util.hh"

#include <execinfo.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include <iostream>

#include <stdexcept>
#include <sstream>

#include <unistd.h>

#include <argp.h>

/*************
 * Arguments *
 *************/

const char* argp_program_bug_address = "<admin@example.com>";

static struct argp_option options[] = {
    { "broker", 'b', "brokerURI", 0, "Address of the ActiveMQ broker." },
    { 0 },
};

struct arguments
{
    std::string dataDirectory;
    std::string logDirectory;

    std::string brokerURI;
    std::string brokerUsername;
    std::string brokerPassword;

    std::string requestQueue;
    std::string responseQueue;

    std::string turnURI;
    std::string turnUsername;
    std::string turnPassword;

    std::string keyDirectory;

    std::string stunURI;
};

void print_arguments(std::ostream& out, struct arguments& arguments)
{
    out << "Configuration options:" << std::endl;
    out << "----------------------" << std::endl;
    out << "Data directory:  " << arguments.dataDirectory << std::endl;
    out << "Log directory:   " << arguments.logDirectory << std::endl;
    out << std::endl;
    out << "Broker address:  " << arguments.brokerURI << std::endl;
    out << "Broker username: " << arguments.brokerUsername << std::endl;
    out << std::endl;
    out << "Request queue:   " << arguments.requestQueue << std::endl;
    out << "Response queue:  " << arguments.responseQueue << std::endl;
    out << std::endl;
    out << "Key directory:   " << arguments.keyDirectory << std::endl;
    out << std::endl;
}

static error_t parse_opt(int key, char* arg, struct argp_state* state)
{
    struct arguments* arguments = (struct arguments*) state->input;

    switch(key) {
        case 'b':
            arguments->brokerURI = std::string(arg);
            break;
    }

    return 0;
}

static struct argp argp = { options, parse_opt, NULL, NULL };

/******************
 * Signal handler *
 ******************/

bool quitSignalRaised = false;
bool abortSignalRaised = false;

/**
 * When SIGTERM/SIGQUIT is called it should stop accepting new connections
 * but still handle ongoing WebRTC connections. It should periodically
 * print the list of connections and for how long they have been recording.
 * When there are no more connections, it should terminate
 *
 * On SIGABRT is should drop all running connections before stopping.
 */
void signal_handler(int signo)
{
    if(signo == SIGTERM || signo == SIGQUIT) {
        quitSignalRaised = true;
    }

    if(signo == SIGABRT) {
        abortSignalRaised = true;
    }
}


/**********************
 * Environment parser *
 **********************/

void env_parse(struct arguments& arguments)
{
    if (const char* dataDirectory = std::getenv("RECORDER_DATADIR"))
        arguments.dataDirectory = dataDirectory;
    if (const char* logDirectory = std::getenv("RECORDER_LOGDIR"))
        arguments.logDirectory = logDirectory;

    if (const char* brokerURI = std::getenv("RECORDER_ACTIVEMQ"))
        arguments.brokerURI = brokerURI;
    if (const char* brokerUsername = std::getenv("RECORDER_ACTIVEMQ_USERNAME"))
        arguments.brokerUsername = brokerUsername;
    if (const char* brokerPassword = std::getenv("RECORDER_ACTIVEMQ_PASSWORD"))
        arguments.brokerPassword = brokerPassword;

    if (const char* requestQueue = std::getenv("RECORDER_REQUEST_QUEUE"))
        arguments.requestQueue = requestQueue;
    if (const char* responseQueue = std::getenv("RECORDER_RESPONSE_QUEUE"))
        arguments.responseQueue = responseQueue;

    if (const char* stunURI = std::getenv("STUN_URI"))
        arguments.stunURI = stunURI;
    if (const char* turnURI = std::getenv("TURN_URI"))
        arguments.turnURI = turnURI;
    if (const char* turnUsername = std::getenv("TURN_USERNAME"))
        arguments.turnUsername = turnUsername;
    if (const char* turnPassword = std::getenv("TURN_PASSWORD"))
        arguments.turnPassword = turnPassword;

    if (const char* keyDirectory = std::getenv("KEY_DIRECTORY"))
        arguments.keyDirectory = keyDirectory;
}

std::vector<std::string> prependDirectory(std::string directory, std::vector<std::string> filenames) 
{
    std::vector<std::string> result;

    for(auto filename: filenames) {
        result.push_back(directory + '/' + filename);
    }

    return result;
}

std::vector<std::string> readFiles(std::vector<std::string> filenames)
{
    std::vector<std::string> keys;

    for(auto filename: filenames) {
        std::cerr << "Reading: " << filename << std::endl;
        std::ifstream f(filename);
        std::string str((std::istreambuf_iterator<char>(f)),
                         std::istreambuf_iterator<char>());
        keys.push_back(str);
    }

    return keys;
}


/********
 * Main *
 ********/


int main(int argc, char** argv)
{
    // Print banner
    std::cerr << "WebRTC Recording Server" << std::endl;
    std::cerr << "Copyright (C) 2015-2019 Ivar Clemens" << std::endl;
    std::cerr << std::endl;

    // Set default arguments
    struct arguments arguments;

    arguments.logDirectory = "/app/logs";
    arguments.dataDirectory = "/app/data";

    arguments.brokerURI = "failover:tcp://broker.example.com:61616";
    arguments.brokerUsername = "webrtc_recorder";
    arguments.requestQueue = "webrtc.request";
    arguments.responseQueue = "webrtc.response";

    arguments.stunURI = "stun:stun.l.google.com:19302";
    arguments.turnURI = "turn:turn.example.com:3478";
    arguments.turnUsername = "webrtc";
    arguments.turnPassword = ""; // must be set via TURN_PASSWORD env var or --turn-password flag

    arguments.keyDirectory = "/app/keys";

    /**
     * The default arguments specified above can be overridden using
     * environment variables and - in some cases - command line options.
     * Command line options take precedence over environment variables.
     */
    env_parse(arguments);
    argp_parse(&argp, argc, argv, 0, 0, &arguments);
    print_arguments(std::cerr, arguments);

    // Load keys
    std::vector<std::string> filenames = listDir(arguments.keyDirectory, files);
    auto fullFilenames = prependDirectory(arguments.keyDirectory, filenames);
    auto keys = readFiles(fullFilenames);

    /**
     * Pass configuration to the application and start it.
     */
    Application application;

    application.setDirectories(arguments.dataDirectory, arguments.logDirectory);
    application.setBroker(arguments.brokerURI, arguments.brokerUsername, arguments.brokerPassword);
    application.setRequestQueue(arguments.requestQueue);
    application.setResponseQueue(arguments.responseQueue);
    application.setStunServer(arguments.stunURI);
    application.setTurnServer(arguments.turnURI, arguments.turnUsername, arguments.turnPassword);
    application.setKeys(keys);

    application.start();

    LOG(INFO) << "Waiting for connections...";
    while(!application.hasStopped()) {
        sleep(1);

        if(quitSignalRaised) {
            application.stop(true);
            quitSignalRaised = false;
        }

        if(abortSignalRaised) {
            application.stop(false);
            quitSignalRaised = false;
        }
    }

    LOG(INFO) << "Shutting down recorder process";
    return 0;
}
