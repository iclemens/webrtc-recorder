#include "ffmpeg_video_stream.hh"

#include <assert.h>
#include <iostream>
#include <stdexcept>


ffmpeg_video_stream::ffmpeg_video_stream(AVFormatContext* oc, int width, int height, AVCodecID codec_id)
{
    AVCodec* codec;

    int ret;

    // Copy AVFormatContext to private variable
    _oc = oc;
    if (_oc == NULL)
        throw std::runtime_error("AVFormatContext is NULL");

    // Find codec
    codec = avcodec_find_encoder(codec_id);
    if (!codec)
        throw std::runtime_error("Could not find codec");

    /* Create new stream */
    _st = avformat_new_stream(oc, NULL);
    if (!_st)
        throw std::runtime_error("Could not allocate stream");

    _st->id = _oc->nb_streams - 1;

    _c = avcodec_alloc_context3(codec);

    if (!_c)
        throw std::runtime_error("Could not allocate an encoding context");

    switch (codec->type) {
        case AVMEDIA_TYPE_VIDEO:
            _c->codec_id = codec_id;
            
            _c->width = width;
            _c->height = height;
            _c->pix_fmt = AV_PIX_FMT_YUV420P;

            _st->time_base = (AVRational){ 1, 1000 };
            _c->time_base = _st->time_base;

            _c->gop_size = 12;

            if (_c->codec_id == AV_CODEC_ID_H264) {
                _c->qmin = -1;
                _c->bit_rate = 0;
                _c->max_b_frames = -1;

                std::cerr << "Setting H264 preset: superfast" << std::endl;

                av_opt_set(_c, "preset", "fast", 0);
                av_opt_set(_c, "crf", "17", 0);
            } else {
                _c->bit_rate = 400000;
            }

            break;

        default:
            std::cerr << "Unknown codec type." << std::endl;
            break;
    }

    if (oc->oformat->flags & AVFMT_GLOBALHEADER)
        _c->flags |= AV_CODEC_FLAG_GLOBAL_HEADER;

    // Allocate picture
    _frame = alloc_picture(_c->pix_fmt, _c->width, _c->height);

    if (!_frame) {
        throw std::runtime_error("Could not allocate picture");
    }

    /* Open the codec */
    ret = avcodec_open2(_c, codec, NULL);
    if (ret < 0)
        ffmpeg_throw_runtime_error(ret);

    ret = avcodec_parameters_from_context(_st->codecpar, _c);
    if (ret < 0)
        throw std::runtime_error("Could not initialize parameters from codec context");
}

int ffmpeg_video_stream::write_packets()
{
    int ret;
    AVCodecContext* c = _c;

    /* Loop until no more packets are available */
    AVPacket pkt;
    int cnt = 0;
    while (true) {
        av_init_packet(&pkt);
        ret = avcodec_receive_packet(c, &pkt);

        /* No more packets available or not ready to emit packet */
        if (ret == AVERROR_EOF || ret == AVERROR(EAGAIN))
            return cnt;

        if (ret < 0)
            ffmpeg_throw_runtime_error(ret);

        /* Write frames to stream */
        av_packet_rescale_ts(&pkt, _c->time_base, _st->time_base);
        pkt.stream_index = _st->index;

        av_interleaved_write_frame(_oc, &pkt);
        av_packet_unref(&pkt);
        cnt++;
    }

    return cnt;
}

void ffmpeg_video_stream::flush()
{
    int ret;
    // codec is deprecated
    AVCodecContext* c = _c;

    if (c == NULL)
        throw std::runtime_error("AVCodecContext is NULL");

    /* Send flush packet */
    ret = avcodec_send_frame(c, NULL);

    if (ret < 0)
        ffmpeg_throw_runtime_error(ret);

    int cnt = write_packets();
    std::cerr << "Flushed " << cnt << " packets" << std::endl;
}

void ffmpeg_video_stream::close()
{
    if (_c != NULL) {
        avcodec_free_context(&_c);
    }
}

ffmpeg_video_stream::~ffmpeg_video_stream()
{
    close();

    if(_frame != NULL) {
        av_frame_free(&_frame);
    }
}

void ffmpeg_video_stream::on_frame(AVFrame* frame)
{
    assert(frame);
    assert(_st);

    AVCodecContext* c = _c;

    assert(c);

    /* Send frame to encoder */
    int ret = avcodec_send_frame(c, frame);

    if (ret < 0)
        ffmpeg_throw_runtime_error(ret);

    write_packets();
}

AVFrame *ffmpeg_video_stream::get_frame()
{
    return _frame;
}
