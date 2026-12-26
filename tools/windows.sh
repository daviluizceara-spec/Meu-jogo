#!/bin/bash
set -eu
: "${SDL2_DIR:?Point SDL2_DIR to the SDL2 x86_64-w64-mingw32 directory}"
mkdir -p build
python3 - <<'PY'
from pathlib import Path
files=['assets/vespera.bin','assets/hud.bin','assets/nacar.bin','assets/motion.bin','audio/whoosh.pcm','audio/impact.pcm']
target=Path('build/resources.h')
if not target.exists() or any(Path(f).stat().st_mtime>target.stat().st_mtime for f in files+['tools/windows.sh']):
    with target.open('w') as out:
        for path in map(Path,files):
            out.write('static const unsigned char '+path.stem+'Data[]={\n')
            data=path.read_bytes()
            for i in range(0,len(data),32):
                out.write(','.join(map(str,data[i:i+32]))+',\n')
            out.write('};\n')
PY
${CXX:-x86_64-w64-mingw32-clang++} -std=c++14 -O2 -s -mwindows -static -DPORTABLE -Ibuild -I"$SDL2_DIR/include" main.cpp \
    "$SDL2_DIR/lib/libSDL2.a" -ldinput8 -ldxguid -ldxerr8 -luser32 -lgdi32 -lwinmm -limm32 -lole32 -loleaut32 -lshell32 -lsetupapi -lversion -luuid -o build/Travessia-111.exe
