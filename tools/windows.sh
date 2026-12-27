#!/bin/bash
set -eu
: "${SDL2_DIR:?Point SDL2_DIR to the SDL2 x86_64-w64-mingw32 directory}"
mkdir -p build
python3 -B tools/calcario.py
python3 tools/windows-resources.py
${CXX:-x86_64-w64-mingw32-clang++} -std=c++14 -O2 -s -mwindows -Wl,--stack,8388608 -static -DPORTABLE -Ibuild -I"$SDL2_DIR/include" main.cpp \
    "$SDL2_DIR/lib/libSDL2.a" -ldinput8 -ldxguid -ldxerr8 -luser32 -lgdi32 -lwinmm -limm32 -lole32 -loleaut32 -lshell32 -lsetupapi -lversion -luuid -o build/Travessia-114.exe
