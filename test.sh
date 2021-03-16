#!/bin/bash

export NAME=rec01
export RECORDER_VERSION=latest
docker run --name $NAME --rm \
    --network host \
    -e STUN_URI=stun:stun.l.google.com:19302 \
    -e TURN_URI=turn:turn.example.com:3478 \
    -e TURN_USERNAME=webrtc \
    -e TURN_PASSWORD=CHANGEME \
    -e RECORDER_DATADIR=/app/data \
    -e RECORDER_LOGDIR=/app/logs \
    -e RECORDER_ACTIVEMQ=failover:tcp://broker.example.com:61616 \
    -e RECORDER_ENVIRONMENTS=production \
    -e RECORDER_ACTIVEMQ_USERNAME=webrtc_recorder \
    -e RECORDER_ACTIVEMQ_PASSWORD=CHANGEME \
    -e RECORDER_REQUEST_QUEUE=webrtc.request.$NAME \
    -e RECORDER_RESPONSE_QUEUE=webrtc.response.$NAME \
    -e KEY_DIRECTORY=/keys \
    -v $PWD/keys:/keys \
    -v $PWD/logs:/app/logs \
    -v $PWD/data:/app/data \
    -it webrtc:$RECORDER_VERSION
