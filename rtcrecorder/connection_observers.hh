#ifndef __CONNECTION_OBSERVERS_HH__
#define __CONNECTION_OBSERVERS_HH__
#pragma once

#include "connection.hh"

/**
 * invoked when the local description has been set.
 */
class SetLocalDescriptionObserver : public webrtc::SetSessionDescriptionObserver
{
  private:
    Connection* _connection;

  public:
    static SetLocalDescriptionObserver* Create(Connection* connection);
    virtual void OnSuccess();
    virtual void OnFailure(webrtc::RTCError error);

  protected:
    SetLocalDescriptionObserver(Connection* connection);
    ~SetLocalDescriptionObserver();
};


/**
 * Invoked when the remote description has been set.
 */
class SetRemoteDescriptionObserver : public webrtc::SetSessionDescriptionObserver
{
  private:
    Connection* _connection;

  public:
    static SetRemoteDescriptionObserver* Create(Connection* connection);
    virtual void OnSuccess();
    virtual void OnFailure(webrtc::RTCError error);

  protected:
    SetRemoteDescriptionObserver(Connection* connection);
    ~SetRemoteDescriptionObserver();
};



#endif
