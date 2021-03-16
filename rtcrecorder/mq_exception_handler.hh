#ifndef __MQ_EXCEPTION_HANDLER_H__
#define __MQ_EXCEPTION_HANDLER_H__

#include <activemq/library/ActiveMQCPP.h>
#include <activemq/core/ActiveMQConnectionFactory.h>

class MQExceptionHandler : public cms::ExceptionListener
{
    public:
        virtual void onException(const cms::CMSException& exception);
};

#endif
