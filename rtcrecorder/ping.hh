#ifndef __PING_HANDLER__
#define __PING_HANDLER__
#pragma once

#include <string>

#include "connection_manager.hh"
#include "mq_response_handler.hh"

class PingHandler
{
  private:
    std::string _address;
    std::string _dataDirectory;
    std::shared_ptr<MQResponseHandler> _responseHandler;
    std::shared_ptr<ConnectionManager> _connectionManager;
    uint64_t _timeStarted;

  public:
    PingHandler(
        std::shared_ptr<ConnectionManager> connectionManager,
        std::shared_ptr<MQResponseHandler> responseHandler,
        std::string dataDirectory);

    void handlePing(long long requestTimestamp = 0);
};

#endif
