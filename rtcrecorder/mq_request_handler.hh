#ifndef __MQ_REQUEST_HANDLER_H__
#define __MQ_REQUEST_HANDLER_H__

#include "connection_manager.hh"
#include "third_party/jsoncpp/source/include/json/json.h"
#include "jwt.hh"
#include "ping.hh"

#include <activemq/library/ActiveMQCPP.h>
#include <activemq/core/ActiveMQConnectionFactory.h>
#include <string>

struct MQRequest
{
    uint64_t timestamp;

    std::string connectionId;

    std::string groupId;
    std::string clientId;

    Json::Value details;
    JwtToken token;
};


/**
 * Handles incoming messages on the webrtc.request channel and
 * forwards them to the correct WebRTCPeerConnection.
 */
class MQRequestHandler : public cms::MessageListener
{
    private:
        std::shared_ptr<ConnectionManager> _connectionManager;
        std::shared_ptr<PingHandler> _pingHandler;

        std::vector<std::string> _keys;

    protected:
        void handleMessage(MQRequest request);
        
        void handleInit(MQRequest request);
        void handleOffer(MQRequest request);
        void handleIce(MQRequest request);

        void handlePing(MQRequest request);

    public:
        MQRequestHandler(std::shared_ptr<ConnectionManager> connectionManager, std::vector<std::string>& keys);
        virtual void onMessage(const cms::Message* message);

        void setPingHandler(std::shared_ptr<PingHandler> pingHandler);
};

#endif
