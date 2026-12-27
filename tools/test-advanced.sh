#!/bin/bash
set -eo pipefail
mkdir -p build/test-save
export SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy
for test in motion combat spring_audio advanced duel pair boss ruins survival pose framing pair_render controller; do
    opts="-O2 -fsanitize=undefined -fno-sanitize-recover=all"
    media=""
    case "$test" in
        controller) media=${FFMPEG_LIBS:-"-lavformat -lavcodec -lavutil"} ;;
    esac
    case "$test" in
        pose|controller) opts="-O3" ;;
        framing|pair_render|boss|ruins) opts="$opts -fsanitize=address" ;;
    esac
    ${CXX:-g++} -std=c++14 $opts ${CXXFLAGS:-} tools/${test}_test.cpp $media ${SDL_LIBS:--lSDL2} -o build/${test}_test
    build/${test}_test
done
