#ifndef __WEBRTC_RECORDER_H__
#define __WEBRTC_RECORDER_H__
#pragma once

#include "../recording/ffmpeg_recorder.hh"
#include "../recording/ffmpeg_video_stream.hh"
#include "../recording/ffmpeg_scaler.hh"
#include "webrtc.hh"

#include <iostream>
#include <vector>

/**
 * The WebRTC recorder accepts video frames from WebRTC and writes them
 * to file using the ffmpeg_recorder class. The file is closed when
 * the webrtc_recorder is destructed.
 */
class webrtc_recorder : public rtc::VideoSinkInterface<webrtc::VideoFrame>
{
  private:
    ffmpeg_recorder _recorder;
    ffmpeg_video_stream* _video_stream;
    ffmpeg_resizer _resizer;

    std::ostream& _log;

    int64_t _t0;

    int _rec_height;
    int _rec_width;

  public:
    webrtc_recorder(std::string filename, std::ostream& log);
    ~webrtc_recorder();

    void close_file();

    // For VideoSinkInterface
    virtual void OnFrame(const webrtc::VideoFrame& frame);
};

#endif
