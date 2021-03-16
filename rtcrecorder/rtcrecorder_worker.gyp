# Copyright (c) 2012 The WebRTC Project Authors. All rights reserved.
#
# Use of this source code is governed by a BSD-style license
# that can be found in the LICENSE file in the root of the source
# tree. An additional intellectual property rights grant can be found
# in the file PATENTS.  All contributing project authors may
# be found in the AUTHORS file in the root of the source tree.
{
  'includes': [
    '../talk/build/common.gypi',
  ],

  'conditions': [
    ['OS=="linux"', {
      'targets': [
       {
         'target_name': 'rtcrecorder_worker',
         'type': 'executable',
         'cflags!': [ '-fno-exceptions' ],
         'cflags_cc!': [ '-fno-exceptions' ],
         'sources': [
           'rtcrecorder_worker/main.cc',
           'rtcrecorder_worker/comm.cc',
           'rtcrecorder_worker/connection_manager.cc',
           'rtcrecorder_worker/connection.cc',
           'rtcrecorder_worker/recording/ffmpeg.cc',
           'rtcrecorder_worker/recording/ffmpeg_recorder.cc',
           'rtcrecorder_worker/recording/ffmpeg_video_stream.cc',
           'rtcrecorder_worker/webrtc/webrtc_recorder.cc',
         ],
         'dependencies': [
            'api/api.gyp:libjingle_peerconnection',
            '<(webrtc_root)/system_wrappers/system_wrappers.gyp:field_trial_default',
            '<(webrtc_root)/system_wrappers/system_wrappers.gyp:metrics_default',
            #'<(DEPTH)/third_party/ffmpeg/ffmpeg.gyp:ffmpeg'
         ],
         'include_dirs': [
	    '/usr/src/ffmpeg/build/include/',
         #   '/usr/include/'
         ],
         'link_settings': {
            'libraries': [
                '-Wl,--start-group',
                '/usr/src/ffmpeg/build/lib/libavcodec.a',
                '/usr/src/ffmpeg/build/lib/libavdevice.a',
                '/usr/src/ffmpeg/build/lib/libavformat.a',
                '/usr/src/ffmpeg/build/lib/libavfilter.a',
                '/usr/src/ffmpeg/build/lib/libavutil.a',
                '/usr/src/ffmpeg/build/lib/libswresample.a',
                '/usr/src/ffmpeg/build/lib/libvpx.a',
                '/usr/src/ffmpeg/build/lib/libx264.a',
                '/usr/src/ffmpeg/build/lib/libx265.a',
                '/usr/src/ffmpeg/build/lib/liblzma.a',
                '/usr/lib/x86_64-linux-gnu/libbz2.a',
                '-Wl,--end-group',

                '-lz'
            ]
         },

          'conditions': [
            ['build_json==1', {
              'dependencies': [
                '<(DEPTH)/third_party/jsoncpp/jsoncpp.gyp:jsoncpp'
              ],
            }],

            ['OS=="linux"', {
              'cflags': [
                '<!@(pkg-config --cflags glib-2.0 gobject-2.0 gtk+-2.0)',
              ],
              'link_settings': {
                'ldflags': [
                  '<!@(pkg-config --libs-only-L --libs-only-other glib-2.0'
                      ' gobject-2.0 gthread-2.0 gtk+-2.0)',
                ],
                'libraries': [
                  '<!@(pkg-config --libs-only-l glib-2.0 gobject-2.0'
                      ' gthread-2.0 gtk+-2.0)',
                  '-lX11',
                  '-lXcomposite',
                  '-lXext',
                  '-lXrender',
                ],
              },
            }],  # OS=="linux"
         ], #conditions

       }],  # recorder...


    }],
  ],
}
