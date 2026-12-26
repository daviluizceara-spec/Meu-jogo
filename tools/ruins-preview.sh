#!/bin/bash
set -euo pipefail
mkdir -p build/film-save
rm -f build/film-save/ruinas-{0,1}.sav
${CXX:-g++} -std=c++14 -O3 ${CXXFLAGS:-} tools/ruins_demo.cpp ${SDL_LIBS:--lSDL2} -o build/region_demo
if [ "${1:-}" = bench ]; then exec build/region_demo; fi
build/region_demo reel 2>build/ruins.log | ffmpeg -v error -y -f rawvideo -pix_fmt bgra -s 1920x1080 -r 60 -i - \
    -c:v libx264 -threads 4 -preset veryfast -crf 20 -pix_fmt yuv420p build/ruins-reel.mp4
ffmpeg -v error -y -i build/ruins-reel.mp4 -f s16le -ar 48000 -ac 2 -i build/ruins.pcm \
    -c:v copy -c:a aac -b:a 160k -movflags +faststart build/travessia-111.mp4
