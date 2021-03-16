#ifndef __SCALER_H__
#define __SCALER_H__
#pragma once

#include "ffmpeg.hh"
#include "ffmpeg_video_stream.hh"

class ffmpeg_resizer
{
  private:
    SwsContext *_resize;
    AVFrame *_frame;

    int _out_width;
    int _out_height;

    void free_resizer();
    void update_resizer();

  public:
    ffmpeg_resizer();
    ~ffmpeg_resizer();

    AVFrame *get_frame(enum AVPixelFormat in_pixfmt, int in_width, int in_height);
    void convert(AVFrame *output);
};

#endif
