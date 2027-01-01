"""Bake the Mundo Vivo 1.9 release from the extracted package directory."""
import hashlib
import io
import json
from pathlib import Path
import struct
import subprocess
import sys
import wave
import zlib

from PIL import Image

package = Path(sys.argv[1])
root = Path("assets")

def manifest(name):
    return json.loads((package / "mundo_vivo" / ("manifesto_" + name + ".json")).read_text())

def verify(row):
    path = (package / row["path"]).resolve()
    assert package.resolve() in path.parents
    data = path.read_bytes()
    assert hashlib.sha256(data).hexdigest() == row["sha256"], path
    return data, path

art = manifest("arte")["assets"]
assert len(art) == 36
names = [row["id"] for row in art]
assert len(set(names)) == len(art)
assert len(manifest("mundo")["rooms"]) == 10
for track in manifest("animacoes")["tracks"]:
    if "frames" in track:
        assert len(track["frames"]) == len(track["durations_s"])
        assert all(duration > 0 for duration in track["durations_s"])
        assert all(name in names for name in track["frames"])

buf = bytearray(struct.pack("<4sI", b"VIV1", len(art)))
for row in art:
    raw, path = verify(row)
    im = Image.open(io.BytesIO(raw)).convert("RGBA")
    bounds = im.getchannel("A").getbbox()
    assert list(im.size) == row["size"] and list(bounds) == row["alpha_bounds"], path
    assert all(0 <= v <= n for v, n in zip(row["pivot_px"], im.size)), path
    im = im.crop(bounds).convert("RGBa")
    r,g,b,a = im.split()
    data = zlib.compress(Image.merge("RGBA", (b,g,r,a)).tobytes(),7)
    x,y = row["pivot_px"]
    buf.extend(struct.pack("<HHffBI", *im.size, x-bounds[0], y-bounds[1], 0, len(data)) + data)
(root / "vivo-art.bin").write_bytes(buf)
Path("vivo_data.h").write_text("#pragma once\nnamespace Vivo {\nenum Frame {\n    " +
    ",\n    ".join(name.replace(".", "_") for name in names) + ", Count\n};\n}\n")

dst = root / "vivo"
dst.mkdir(exist_ok=True)
for row in manifest("audio")["audio"]:
    _, path = verify(row)
    assert row["sample_rate"] == 48000 and row["channels"] == 2 and row["loop_start_sample"] == 0
    pcm = subprocess.check_output(["ffmpeg","-nostdin","-v","error","-i",str(path),"-ar","24000","-ac","2","-f","s16le","-"])
    assert abs(len(pcm)//4 - row["loop_end_exclusive"]//2) <= 4, path
    with wave.open(str(dst / (row["id"]+".wav")), "wb") as file:
        file.setparams((2,2,24000,0,"NONE",""))
        file.writeframes(pcm)
print("36 sprites, 10 room profiles and six ambience loops verified")
