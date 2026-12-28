"""Verify the extracted PS4 active layers with the game's SpringStream decoder.

Run in the repository root with the host ps4_stream_test executable and
the assets directory extracted from a package as arguments.
"""
from pathlib import Path
import json
import struct
import subprocess
import sys
import tempfile

test, extracted = sys.argv[1:]
assets = Path(extracted)
source = Path("assets/nascente.bin")
with source.open("rb") as original, tempfile.NamedTemporaryFile() as regional:
    magic, count = struct.unpack("<4sI", original.read(8))
    assert magic == b"NAS2"
    regional.write(magic + bytes(4))
    kept = 0
    for _ in range(count):
        header = original.read(56)
        name, w, h, x, y, layer, n = struct.unpack("<32s6i", header)
        size = w*h*n*(1 if layer == 45 else 4)
        if layer in (0, 10, 18):  # legacy standalone panorama
            original.seek(size, 1)
            continue
        regional.write(header)
        regional.write(original.read(size))
        kept += 1
    grid = original.read()
    levels = json.loads(Path("ldtk/Ruinas-do-Silencio.ldtk").read_text())["levels"]
    spring = next(l for l in levels if l["identifier"]=="A_Nascente")
    collision = next(a for a in spring["layerInstances"] if a["__identifier"]=="Collision")
    assert grid == bytes(collision["intGridCsv"])
    regional.write(grid)
    regional.seek(4)
    regional.write(struct.pack("<I", kept))
    regional.flush()
    print(kept, "active records, grid matches LDtk", flush=True)
    subprocess.run([test, assets/"nascente.zbin", regional.name], check=True)
for key in ("guardian", "interface"):
    print(key, flush=True)
    subprocess.run([test, assets/(key+".zbin"), Path("assets")/(key+".bin")], check=True)
