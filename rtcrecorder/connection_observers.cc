#include "connection_observers.hh"


/*******************************
 * SetLocalDescriptionObserver *
 *******************************/


SetLocalDescriptionObserver* SetLocalDescriptionObserver::Create(Connection *connection)
{
    return new rtc::RefCountedObject<SetLocalDescriptionObserver>(connection);
}

SetLocalDescriptionObserver::SetLocalDescriptionObserver(Connection* connection)
{
    _connection = connection;
}

SetLocalDescriptionObserver::~SetLocalDescriptionObserver()
{
}

void SetLocalDescriptionObserver::OnSuccess()
{
    if(_connection)
        _connection->OnSetLocalDescriptionSuccess();
}

void SetLocalDescriptionObserver::OnFailure(webrtc::RTCError error)
{
    if(_connection)
        _connection->OnSetLocalDescriptionFailure(error.message());
}


/********************************
 * SetRemoteDescriptionObserver *
 ********************************/


SetRemoteDescriptionObserver* SetRemoteDescriptionObserver::Create(Connection* connection)
{
    return new rtc::RefCountedObject<SetRemoteDescriptionObserver>(connection);
}

SetRemoteDescriptionObserver::SetRemoteDescriptionObserver(Connection* connection)
{
    _connection = connection;
}

SetRemoteDescriptionObserver::~SetRemoteDescriptionObserver()
{
}

void SetRemoteDescriptionObserver::OnSuccess()
{
    if(_connection)
        _connection->OnSetRemoteDescriptionSuccess();
}

void SetRemoteDescriptionObserver::OnFailure(webrtc::RTCError error)
{
    if(_connection)
        _connection->OnSetRemoteDescriptionFailure(error.message());
}
