#ifndef __RECORDER_H__
#define __RECORDER_H__
#pragma once

#include "ffmpeg.hh"
#include "ffmpeg_video_stream.hh"

#include <iostream>
#include <vector>


/**
 * Wraps encoding of one or more video streams to a file.
 * Note that all streams have to be added _before_ the
 * open_file() function is called.
 */
class ffmpeg_recorder
{
  private:
    std::string _filename;

    AVOutputFormat *_fmt;
    AVFormatContext *_oc;

    std::vector<ffmpeg_video_stream *> _streams;

    bool _open;

  protected:
    bool guess_format();
    bool setup_context();
    bool teardown_context();

  public:
    ffmpeg_recorder(std::string filename);
    ~ffmpeg_recorder();

    void open_file();
    bool close_file();
    bool is_open();

    ffmpeg_video_stream *add_video_stream(int width, int height);

    void list_codecs();
};

#endif
