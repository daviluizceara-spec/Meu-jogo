#!/bin/sh
set -eu
mkdir -p build assets
python3 -B tools/calcario.py
if [ ! -e assets/motion.bin ] || [ tools/approved.png -nt assets/motion.bin ] || [ tools/rig.cpp -nt assets/motion.bin ] || [ tools/bake.cpp -nt assets/motion.bin ]; then
    ${CXX:-g++} -std=c++17 -O3 tools/rig.cpp -lpng -o build/rig
    build/rig
fi
for sheet in vespera hud nacar; do
    if [ ! -e "assets/$sheet.bin" ] || [ "tools/$sheet.svg" -nt "assets/$sheet.bin" ] || [ tools/bake-vespera.py -nt "assets/$sheet.bin" ]; then
        python3 tools/bake-vespera.py "$sheet"
    fi
done
for source in tools/guardian.svg tools/sanctum.svg tools/regalia.svg tools/bake-vespera.py; do
    if [ ! -e assets/guardian.bin ] || [ "$source" -nt assets/guardian.bin ]; then
        python3 tools/bake-vespera.py guardian
        break
    fi
done
