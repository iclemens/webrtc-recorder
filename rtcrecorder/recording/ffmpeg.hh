#ifndef __FFMPEG_H__
#define __FFMPEG_H__

/* This suppresses an error regarding old-style designators... */
#include <algorithm>
#include <string>

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/opt.h>
#include <libavutil/imgutils.h>
#include <libswscale/swscale.h>
}

AVFrame* alloc_picture(enum AVPixelFormat pix_fmt, int width, int height);
std::string ffmpeg_error_to_string(int errnum);
void ffmpeg_throw_runtime_error(int errnum);

#endif
