# WebRTC Recorder

A native WebRTC media server, written in C++, that receives and records a
participant's webcam stream server-side. Originally built as part of a
webcam-based research/experiment platform: participants were routed to an
available recorder instance by a load-balancer, the recorder captured their
session over WebRTC (with STUN/TURN for NAT traversal), and completion events
were published to an ActiveMQ queue for downstream processing.

This is a squashed, single-commit portfolio snapshot — secrets and
company-internal hostnames from the original repo have been removed or
replaced with placeholders/environment variables. See `LICENSE` for terms.

## Building

Build image:

    docker build -f Dockerfile.build . -t webrtc_build

Recorder image:

    docker build . -t webrtc
    npm run build

## Running

    export NAME=rec01
    export RECORDER_VERSION=latest
    docker run --name $NAME --restart always \
        --network host \
        -e STUN_URI=stun:stun.l.google.com:19302 \
        -e TURN_URI=turn:turn.example.com:3478 \
        -e TURN_USERNAME=webrtc \
        -e TURN_PASSWORD=$TURN_PASSWORD \
        -e RECORDER_DATADIR=/app/data \
        -e RECORDER_LOGDIR=/app/logs \
        -e RECORDER_ACTIVEMQ=failover:tcp://broker.example.com:61616 \
        -e RECORDER_ACTIVEMQ_USERNAME=webrtc_recorder \
        -e RECORDER_ACTIVEMQ_PASSWORD=$RECORDER_ACTIVEMQ_PASSWORD \
        -e RECORDER_REQUEST_QUEUE=webrtc.request.$NAME \
        -e RECORDER_RESPONSE_QUEUE=webrtc.response.$NAME \
        -v /var/recorder/logs:/app/logs \
        -v /var/recorder/data:/app/data \
        -it registry.example.com/webrtc:$RECORDER_VERSION bash

Use `--network host` to make all ports available.

Debug run:

    docker run --cap-add=SYS_PTRACE --security-opt seccomp=unconfined \
        -v $PWD/rtcrecorder:/build/webrtc/src/rtcrecorder \
        -it recorder-dev bash

## Todo

- [ ] When a ready signal has been sent but no connection is established afterwards the connection is not being reset.
- [ ] Flushing a buffer containing 2 frames always gets followed by a connection close.
- [ ] Send start time of session with session ids in the management message.
