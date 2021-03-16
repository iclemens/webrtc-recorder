#include "mq_exception_handler.hh"

void MQExceptionHandler::onException(const cms::CMSException& exception)
{
    std::cerr << "Message queue exception: " << exception.getMessage() << std::endl;
}
