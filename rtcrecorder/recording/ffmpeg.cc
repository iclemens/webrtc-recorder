#include "ffmpeg.hh"

#include <stdexcept>
#include <string>

/**
 * Allocate a new video frame with the specified dimensions.
 */
AVFrame* alloc_picture(enum AVPixelFormat pix_fmt, int width, int height)
{
  int ret;
  AVFrame* frame = av_frame_alloc();

  if (frame == NULL) {
    return NULL;
  }

  frame->format = pix_fmt;
  frame->width = width;
  frame->height = height;

  ret = av_frame_get_buffer(frame, 0);

  if (ret < 0) {
      av_frame_free(&frame);
      ffmpeg_throw_runtime_error(ret);
  }

  return frame;
}

/**
 * Converts an ffmpeg error code into a human readable string.
 */
std::string ffmpeg_error_to_string(int errnum)
{
    char buffer[512];
    av_strerror(errnum, buffer, 512);
    return std::string(buffer);
}

/**
 * Throws a new runtime error with the ffmpeg error string as its message.
 */
void ffmpeg_throw_runtime_error(int errnum)
{
    throw std::runtime_error(ffmpeg_error_to_string(errnum));
}
