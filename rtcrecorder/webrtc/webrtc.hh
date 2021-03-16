#ifndef __WEBRTC_H__
#define __WEBRTC_H__

#pragma once
//#include "api/test/fakeconstraints.h"
#include "api/video/video_source_interface.h"
#include "api/media_stream_interface.h"
#include "api/peer_connection_interface.h"
#include "api/create_peerconnection_factory.h"
#include "rtc_base/logging.h"
#include "rtc_base/net_helpers.h"
#include "rtc_base/physical_socket_server.h"
#include "rtc_base/signal_thread.h"
#include "rtc_base/third_party/sigslot/sigslot.h"
#include "rtc_base/ssl_adapter.h"
#include "rtc_base/thread.h"
#include "media/base/media_channel.h"
#include "media/base/video_common.h"
#include "third_party/jsoncpp/source/include/json/json.h"
#include "rtc_base/logging.h"
#include "api/audio_codecs/builtin_audio_decoder_factory.h"
#include "api/audio_codecs/builtin_audio_encoder_factory.h"
#include "api/video_codecs/builtin_video_decoder_factory.h"
#include "api/video_codecs/builtin_video_encoder_factory.h"
#include "modules/audio_device/include/audio_device.h"

#define LOG RTC_LOG

#endif
