#!/bin/bash
set -eu -o pipefail
mkdir -p build
${CXX:-g++} -std=c++17 -O3 tools/demo.cpp -o build/demo
build/demo all 2>build/demo.log | ffmpeg -v error -y -f rawvideo -pix_fmt bgra -s 1920x1080 -r 60 -i - -vf scale=1280:720:flags=lanczos -c:v libx264 -threads 2 -preset veryfast -crf 17 -pix_fmt yuv420p -movflags +faststart build/travessia.mp4
