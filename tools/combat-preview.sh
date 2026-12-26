#!/bin/bash
set -eu -o pipefail
mkdir -p build
${CXX:-g++} -std=c++14 -O3 ${CXXFLAGS:-} tools/combat_demo.cpp ${SDL_LIBS:--lSDL2} -o build/combat
# Keep the complete 1080p gameplay framing, including attacks and landing.
mode=${1:-}
output=build/combate-103.mp4
quality=16
if [ "$mode" = boss ]; then output=build/travessia-110.mp4; quality=18; fi
if [ "$mode" = advanced ]; then output=build/travessia-104.mp4; fi
if [ "$mode" = duel ]; then output=build/vespera-107.mp4; fi
if [ "$mode" = survival ]; then output=build/travessia-108.mp4; fi
if [ "$mode" = pair ]; then output=build/travessia-109.mp4; fi
build/combat $mode render 2>build/combat.log | ffmpeg -v error -y -f rawvideo -pix_fmt bgra -s 1920x1080 -r 60 -i - \
    -c:v libx264 -threads 3 -preset veryfast -crf "$quality" -pix_fmt yuv420p build/session.mp4
ffmpeg -v error -y -i build/session.mp4 -f s16le -ar 48000 -ac 2 -i build/combat.pcm \
    -c:v copy -c:a aac -b:a 160k -movflags +faststart "$output"
