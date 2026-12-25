#!/bin/sh
set -eu
mkdir -p build assets
if [ ! -e assets/motion.bin ] || [ tools/approved.png -nt assets/motion.bin ] || [ tools/rig.cpp -nt assets/motion.bin ] || [ tools/bake.cpp -nt assets/motion.bin ]; then
    ${CXX:-g++} -std=c++17 -O3 tools/rig.cpp -lpng -o build/rig
    build/rig
fi
if [ ! -e assets/vespera.bin ] || [ tools/vespera.svg -nt assets/vespera.bin ] || [ tools/bake-vespera.py -nt assets/vespera.bin ]; then
    python3 tools/bake-vespera.py
fi
