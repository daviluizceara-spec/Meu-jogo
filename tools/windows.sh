#!/bin/bash
set -eu
: "${SDL2_DIR:?Point SDL2_DIR to the SDL2 x86_64-w64-mingw32 directory}"
mkdir -p build
ff=${FFMPEG_DIR:-build/ffmpeg/windows/install}
test -f "$ff/lib/libavcodec.a" || { echo "Run tools/ffmpeg.sh windows first"; exit 1; }
python3 -B tools/nascente.py
python3 -B tools/region_art.py
python3 -B tools/npc.py
python3 -B tools/interface.py
python3 -B tools/interativos.py
python3 tools/audio-bank.py
python3 tools/stream-assets.py
test -s assets/forgotten-score.pcm && test -s assets/forgotten-water.wav || python3 tools/forgotten-assets.py
python3 tools/windows-resources.py
${CXX:-x86_64-w64-mingw32-clang++} -std=c++14 -O2 -s -mwindows -Wl,--stack,8388608 -static -DPORTABLE -Ibuild -I"$SDL2_DIR/include" -I"$ff/include" main.cpp -L"$ff/lib" -lavformat -lavcodec -lavutil -lbcrypt \
    "$SDL2_DIR/lib/libSDL2.a" -ldinput8 -ldxguid -ldxerr8 -luser32 -lgdi32 -lwinmm -limm32 -lole32 -loleaut32 -lshell32 -lsetupapi -lversion -luuid -o "${OUT:-build/Travessia-164-mundo-vivo.exe}"
