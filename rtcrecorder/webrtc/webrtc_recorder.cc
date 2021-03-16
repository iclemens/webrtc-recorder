#include "webrtc_recorder.hh"
#include <stdexcept>

/**
 * Converts WebRTC video frame into an AVFrame for use with ffmpeg.
 */
void webrtc_to_ffmpeg_frame(
    const webrtc::VideoFrame& source_frame,
    AVFrame* dest_frame, uint64_t t0)
{
    dest_frame->format = AV_PIX_FMT_YUV420P;
    dest_frame->width = source_frame.width();
    dest_frame->height = source_frame.height();

    const webrtc::I420BufferInterface* buffer = source_frame.video_frame_buffer()->GetI420();

    dest_frame->linesize[0] = buffer->StrideY();
    dest_frame->linesize[1] = buffer->StrideU();
    dest_frame->linesize[2] = buffer->StrideV();

    dest_frame->data[0] = (uint8_t*)buffer->DataY();
    dest_frame->data[1] = (uint8_t*)buffer->DataU();
    dest_frame->data[2] = (uint8_t*)buffer->DataV();

    dest_frame->pts = (source_frame.timestamp_us() - t0) / 1000;
}

webrtc_recorder::webrtc_recorder(std::string filename, std::ostream& log)
    : _recorder(filename), _log(log), _t0(0)
{  
    _rec_width = 1280;   
}


void webrtc_recorder::close_file()
{
    _log << "webrtc_recorder::close_file()" << std::endl;
    _recorder.close_file();
}


webrtc_recorder::~webrtc_recorder()
{
    _log << "webrtc_recorder::~webrtc_recorder()" << std::endl;
}


/**
 * Send the frame off to the encoder. It is essential that the encoder
 * returns as fast as possible, otherwise frames will be lost.
 */
void webrtc_recorder::OnFrame(const webrtc::VideoFrame& frame)
{
    // Save timestamp of first frame to compute timestamp relative to
    // first frame later on.
    if(_t0 == 0) {
        _t0 = frame.timestamp_us();
    }

    AVFrame *ffmpeg_frame = _resizer.get_frame(AV_PIX_FMT_YUV420P, frame.width(), frame.height());
    webrtc_to_ffmpeg_frame(frame, ffmpeg_frame, _t0);

    if (!_recorder.is_open()) {
        /* Compute height of recorded image, keeping original aspect ratio */
        _rec_height = (frame.height() * _rec_width) / frame.width();

        _video_stream = _recorder.add_video_stream(_rec_width, _rec_height);
        std::cerr << "Output resolution is: " << _rec_width << "x" << _rec_height << std::endl;
        try {
            _recorder.open_file();
        } catch(std::runtime_error& e) {
            _log << "open_file failed: " << e.what() << std::endl; 
        } catch(...) {
            _log << "open_file threw an exception" << std::endl;
        }
    }

    AVFrame *output_frame = _video_stream->get_frame();
    _resizer.convert(output_frame);

    /* Record the actual frame */
    if (_recorder.is_open()) {
      _log << "writing frame, pts: " << output_frame->pts << std::endl;

      try {
        _video_stream->on_frame(output_frame);
      } catch(std::runtime_error& e) {
        _log << "on_frame failed: " << e.what() << std::endl; 
      } catch (...) {
        _log << "on_frame threw an exception" << std::endl;
      }
    } else {
      _log << "ignoring frame because recorder is not available" << std::endl;
    }
}
