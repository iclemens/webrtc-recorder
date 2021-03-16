#ifndef __VIDEO_STREAM_H__
#define __VIDEO_STREAM_H__
#pragma once

#include "ffmpeg.hh"

/**
 * Represents a video stream.
 */
class ffmpeg_video_stream
{
  private:
    AVFormatContext* _oc;
    AVCodecContext* _c;
    AVStream* _st;
    AVFrame* _frame;

    int write_packets();

  public:
    ffmpeg_video_stream(AVFormatContext* oc, int width, int height, AVCodecID codec_id);
    virtual ~ffmpeg_video_stream();

    void flush();
    void close();
    virtual void on_frame(AVFrame* frame);

    AVFrame *get_frame();
};

#endif
