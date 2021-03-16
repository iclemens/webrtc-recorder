#ifndef __MQ_RESPONSE_HANDLER__
#define __MQ_RESPONSE_HANDLER__
#pragma once

#include "connection.hh"

#include <activemq/library/ActiveMQCPP.h>
#include <activemq/core/ActiveMQConnectionFactory.h>
#include <string>

class MQResponseHandler : public AbstractConnectionEventHandler
{
  private:
    std::shared_ptr<cms::Session> _session;
    std::shared_ptr<cms::MessageProducer> _producer;

  public:
    MQResponseHandler(std::shared_ptr<cms::Session> session, std::shared_ptr<cms::MessageProducer> producer);
    void sendMessage(Connection* connection, std::string reply);
    void sendMessage(Connection* connection, Json::Value reply);
    void onReady(Connection *connection);
    void onIce(Connection *connection, std::string sdp_mid, int sdp_mline_index, std::string sdp);
    void onAnswer(Connection *connection, std::string answer);
    void onError(Connection* connection, std::string error);

    void sendManagementMessage(Json::Value message);
};

#endif
