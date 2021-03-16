#include "ffmpeg_recorder.hh"

#include <stdexcept>


ffmpeg_recorder::ffmpeg_recorder(std::string filename)
{
    _open = false;
    _filename = filename;
    _fmt = NULL;
    _oc = NULL;

    if(!guess_format()) {
        throw std::runtime_error("Could not establish container file format");
    }

    if(!setup_context()) {
        throw std::runtime_error("Could not setup context");
    }
}


/**
 * Determine container format based on filename.
 */
bool ffmpeg_recorder::guess_format()
{
    /* Infer format from filename */
    _fmt = av_guess_format(NULL, _filename.c_str(), NULL);

    /* Use default if not possible */
    if(_fmt == NULL) {
      _fmt = av_guess_format("mpeg", NULL, NULL);
    }

    if(_fmt == NULL) {
      std::cerr << "Could not find suitable output format" << std::endl;
      return false;
    }

    return true;
}


bool ffmpeg_recorder::setup_context()
{
    if(_fmt == NULL)
        return false;

    _oc = avformat_alloc_context();
    if(_oc == NULL) {
      std::cerr << "Could not allocate output context" << std::endl;
      return false;
    }

    _oc->oformat = _fmt;
    return true;
}


bool ffmpeg_recorder::teardown_context()
{
    if(_oc == NULL)
        return false;

    av_free(_oc);
    return true;
}


/**
 * Opens the video file to start recording. Streams should be added
 * before calling this function.
 * 
 * FIXME: This function can throw exceptions. These are not caught.
 */
void ffmpeg_recorder::open_file()
{
    int ret;

    if(_oc == NULL)
        throw std::runtime_error("AVFormatContext is NULL");

    if(avio_open(&_oc->pb, _filename.c_str(), AVIO_FLAG_WRITE) < 0)
        throw std::runtime_error("Could not open video output, filename = " + _filename);

    if(_oc->pb == NULL)
        throw std::runtime_error("Could not open video output, filename = " + _filename);

    ret = avformat_write_header(_oc, NULL);

    if(ret != 0)
        ffmpeg_throw_runtime_error(ret);

    _open = true;
}


bool ffmpeg_recorder::is_open()
{
    return _open;
}


bool ffmpeg_recorder::close_file()
{
    if(_oc == NULL)
        return false;

    if (!is_open()) {
        return false;
    }

    _open = false;

    for(auto stream = _streams.begin(); stream != _streams.end(); stream++) {
        ffmpeg_video_stream *vs = *stream;

        try {
            vs->flush();
        } catch(std::runtime_error e) {
            std::cerr << "Error while flushing packets: " << e.what() << std::endl;
        }
    }

    std::cerr << "Writing trailer." << std::endl;
    int ret = av_write_trailer(_oc);

    if(ret < 0) {
        std::cerr << "Error writing trailer: " << ffmpeg_error_to_string(ret) << std::endl;
    }

    for(auto stream = _streams.begin(); stream != _streams.end(); stream++) {
        ffmpeg_video_stream *vs = *stream;

        try {
            vs->close();
        } catch(std::runtime_error e) {
            std::cerr << "Error closing stream: " << e.what() << std::endl;
        }
    }

    if(!(_oc->flags & AVFMT_NOFILE)) {
        avio_closep(&_oc->pb);
    }

    return true;
}


/**
 * Prints a list of available codecs,
 */
void ffmpeg_recorder::list_codecs()
{
    std::cerr << "Available codecs:" << std::endl;
    std::cerr << "-----------------" << std::endl;

    const AVCodec *codec;
    void *state;

	while((codec = av_codec_iterate(&state)) != NULL) {    
        std::cerr << codec->id << ": "
                  << codec->long_name << std::endl;
    }
}


ffmpeg_video_stream *ffmpeg_recorder::add_video_stream(int width, int height)
{
    ffmpeg_video_stream *vs = new ffmpeg_video_stream(_oc, width, height, AV_CODEC_ID_H264);
    _streams.push_back(vs);
    return vs;
}


ffmpeg_recorder::~ffmpeg_recorder()
{
    std::cerr << "~ffmpeg_recorder()" << std::endl;

    if(_open)
        close_file();
    
    std::cerr << "deleting stream" << std::endl;

    for(auto stream = _streams.begin(); stream != _streams.end(); stream++) {
        ffmpeg_video_stream *vs = *stream;
        delete vs;
    }

    std::cerr << "teardown context" << std::endl;

    teardown_context();
}
