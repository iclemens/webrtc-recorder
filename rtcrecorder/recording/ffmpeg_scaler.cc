#include "ffmpeg_scaler.hh"

#include <stdexcept>
#include <iostream>
#include <cassert>

ffmpeg_resizer::ffmpeg_resizer()
{
    _resize = NULL;
    _frame = NULL;
    _out_width = 0;
    _out_height = 0;
}

ffmpeg_resizer::~ffmpeg_resizer()
{
    free_resizer();

    if(_frame != NULL) {
        av_frame_free(&_frame);
    }
}

/**
 * Returns a reusable input frame.
 */
AVFrame *ffmpeg_resizer::get_frame(enum AVPixelFormat in_pixfmt, int in_width, int in_height)
{
    assert(in_pixfmt == AV_PIX_FMT_YUV420P);

    if (_frame != NULL && (_frame->width != in_width || _frame->height != in_height)) {
        av_frame_free(&_frame);
        free_resizer();
    }

    if (_frame == NULL) {
        std::cerr << "ffmpeg_resizer: allocating frame: " << in_width << "x" << in_height << std::endl;
        _frame = alloc_picture(in_pixfmt, in_width, in_height);
    }

    return _frame;
}

/**
 * Performs conversion
 */
void ffmpeg_resizer::convert(AVFrame *output)
{
    assert(output->format == AV_PIX_FMT_YUV420P);
    assert(output->width > 0);
    assert(output->height > 0);

    if (output->width != _out_width || output->height != _out_height) {
        free_resizer();
        _out_width = output->width;
        _out_height = output->height;
    }

    if (_resize == NULL) {
        update_resizer();
    }

    sws_scale(_resize, _frame->data, _frame->linesize, 0, _frame->height,
              output->data, output->linesize);
    av_frame_copy_props(output, _frame);
}

void ffmpeg_resizer::free_resizer()
{
  if(_resize != NULL) {
    sws_freeContext(_resize);
    _resize = NULL;
  }
}


void ffmpeg_resizer::update_resizer()
{
  free_resizer();

  std::cerr << "ffmpeg_resizer: updating resizer: " << _out_width << "x" << _out_height << std::endl;

  _resize = sws_getContext(
    _frame->width, _frame->height, AV_PIX_FMT_YUV420P,
    _out_width, _out_height, AV_PIX_FMT_YUV420P,
    SWS_BICUBIC, NULL, NULL, NULL);

  if(_resize == NULL) {
    throw std::runtime_error("could not initialize swsscaling context");
  }
}
