
######################
# RTC Recorder Build #
######################

FROM webrtc_build as recorder-rebuild

COPY rtcrecorder $WEBRTC_DIRECTORY/src/rtcrecorder

COPY package.json $WEBRTC_DIRECTORY/package.json
RUN echo "#define RECORDER_VERSION \"$(cat $WEBRTC_DIRECTORY/package.json | grep \"version\" | cut -f 4 -d\")\"" > $WEBRTC_DIRECTORY/src/rtcrecorder/version.hh

COPY BUILD.gn.new $WEBRTC_DIRECTORY/src/BUILD.gn
ENV FFMPEG_DIRECTORY "/build/ffmpeg"
ENV CMS_DIRECTORY "/build/activemq-cpp"

WORKDIR "$WEBRTC_DIRECTORY/src" 
RUN gn gen out/Default --args="$GN_ARGS" && ninja -C out/Default

################
# RTC Recorder #
################

FROM debian:sid as recorder

RUN apt-get update && apt-get install -y libx11-6 libc++1 gdb

RUN mkdir -p /app/bin /app/lib 
RUN mkdir -p /app/logs/production
RUN mkdir -p /app/logs/development
RUN mkdir -p /app/data/production
RUN mkdir -p /app/data/development
ENV LD_LIBRARY_PATH /app/lib

COPY --from=recorder-rebuild "/build/activemq-cpp/build/lib/libapr-1.so" "/app/lib/libapr-1.so"
COPY --from=recorder-rebuild "/build/activemq-cpp/build/lib/libapr-1.so.0" "/app/lib/libapr-1.so.0"
COPY --from=recorder-rebuild "/build/activemq-cpp/build/lib/libactivemq-cpp.so" "/app/lib/libactivemq-cpp.so"
COPY --from=recorder-rebuild "/build/activemq-cpp/build/lib/libactivemq-cpp.so.19" "/app/lib/libactivemq-cpp.so.19"
COPY --from=recorder-rebuild "/build/webrtc/src/out/Default/rtcrecorder" "/app/bin/rtcrecorder"

CMD [ "/app/bin/rtcrecorder" ]

#echo '/tmp/core.%h.%e.%t' > /proc/sys/kernel/core_pattern
#ulimit -c unlimited