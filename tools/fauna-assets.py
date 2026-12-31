"""Bake the approved 1.5/1.6 asset bundle for the isolated Travessia trial."""
import hashlib
import io
import json
from pathlib import Path, PurePosixPath
import re
import struct
import sys
import wave
import zlib
from zipfile import ZipFile

from PIL import Image


def verify(condition, message):
    if not condition:
        raise ValueError(message)


def bake(path):
    with ZipFile(path) as archive:
        verify(len(set(archive.namelist())) == len(archive.namelist()), "Duplicate ZIP members")
        index = json.loads(archive.read("manifest.json"))
        ids = ["casco_de_vertente", "saltador", "esporideo"]
        verify(index["enemy_ids"] == ids and index["stages"] == ["1.5", "1.6"], "Wrong bundle")
        header = '#pragma once\n// Generated from the 1.5 and 1.6 manifests.\nnamespace Fauna {\n'
        art = bytearray()
        pcm = bytearray()
        names, sound_ids = [], []
        for package in index["packages"]:
            root = package["root"]
            manifest = json.loads(archive.read(package["manifest"]))
            enemies = manifest.get("enemies", [manifest])
            verify([enemy.get("id", manifest.get("enemy", {}).get("id")) for enemy in enemies]
                   == package["enemy_ids"], root)

            def source(row):
                member = PurePosixPath(row["path"])
                verify(not member.is_absolute() and ".." not in member.parts, member)
                entry = archive.getinfo(root + str(member))
                verify(0 < entry.file_size < 4 * 1024 * 1024, entry.filename)
                data = archive.read(entry)
                verify(hashlib.sha256(data).hexdigest() == row["sha256"], entry.filename)
                return data

            def picture(name, row):
                verify(re.fullmatch(r"[a-z0-9_]+", name) and name not in names, name)
                with Image.open(io.BytesIO(source(row))) as image:
                    w, h = image.size
                    verify(image.mode == "RGBA" and [w, h] == row["size"] and max(w, h) <= 512, name)
                    bounds = image.getchannel("A").getbbox()
                    expected = row.get("opaque_bounds", bounds)
                    opaque = image.getchannel("A").point(lambda a: 255 if a >= 32 else 0).getbbox()
                    verify(bounds and ("opaque_bounds" not in row or (opaque and max(abs(a-b) for a,b in zip(opaque,expected)) <= 3)), name)
                    px, py = row.get("pivot_px", [e*f for e, f in zip(row.get("pivot_normalized", []), (w,h))])
                    verify(0 <= px <= w and 0 <= py <= h, name)
                    cropped = image.crop(bounds)
                    data = bytearray()
                    pixels = getattr(cropped, "get_flattened_data", cropped.getdata)
                    for r,g,b,a in pixels():
                        data.extend(((b*a+127)//255,(g*a+127)//255,(r*a+127)//255,a))
                compressed = zlib.compress(data, 9)
                art.extend(struct.pack("<HHffBI", *cropped.size, px-bounds[0], py-bounds[1], 0, len(compressed)))
                art.extend(compressed)
                names.append(name)

            for enemy, name in zip(enemies, package["enemy_ids"]):
                frames = {}
                for row in enemy["frames"]:
                    frames[row["id"]] = len(names)
                    picture(name + "_" + row["id"], row)
                for clip, spec in enemy["animations"].items():
                    verify(len(spec["frames"]) == len(spec["durations_ms"]) <= 4, clip)
                    markers = spec.get("markers", {})
                    steps = markers.get("footstep", markers.get("root_step", []))
                    end = 0
                    values = []
                    for pos, (key, ms) in enumerate(zip(spec["frames"], spec["durations_ms"])):
                        verify(ms > 0, clip)
                        end += ms
                        values.append(f"{{{frames[key]}, {(end*120+500)//1000}, {str(pos in steps).lower()}}}")
                    header += f'constexpr Clip {name}_{clip}{{{{' + ", ".join(values) + "}, "
                    header += f'{len(values)}, {str(spec["loop"]).lower()}' + "};\n"
            for row in manifest.get("projectile_textures", []):
                picture(row["id"], row)
            for row in manifest["audio"]:
                name = row["id"].replace(".", "_")
                if root == "casco_de_vertente/":
                    name = "casco_" + name
                verify(name not in sound_ids and re.fullmatch(r"[a-z0-9_]+", name), name)
                with wave.open(io.BytesIO(source(row))) as w:
                    frames = w.getnframes()
                    verify((w.getframerate(), w.getsampwidth(), w.getnchannels()) == (48000,2,1)
                           and frames == row["duration_ms"]*48, name)
                    values = list(x[0] for x in struct.iter_unpack("<h",w.readframes(frames)))
                verify(len(values)==frames and max(map(abs,values))<32767, name)
                blocks = [sum(x*x for x in values[i:i+480]) for i in range(0,frames,480)]
                onset = next(i for i,v in enumerate(blocks) if v>max(blocks)*.012)
                limit = 26 if "step" in name else 70
                values = values[max(0,onset*480-288):onset*480+limit*480]
                samples = bytearray()
                for i, val in enumerate(values):
                    taper = min(i/192, (len(values)-i-1)/1536, 1)
                    samples.extend(struct.pack("<h",round(val*taper)))
                pcm.extend(struct.pack("<I",len(values)))
                pcm.extend(samples)
                sound_ids.append(name)
        verify((len(names), len(sound_ids)) == (52,18), "Wrong asset totals")
        header += "enum ImageId { " + ", ".join(f"{name}={48+i}" for i,name in enumerate(names[48:])) + ", ImageCount };\n"
        header += "enum SoundId { " + ", ".join("snd_"+key for key in sound_ids) + ", SoundCount };\n}\n"
        Path("assets").mkdir(exist_ok=True)
        Path("assets/fauna-art.bin").write_bytes(b"F16V"+struct.pack("<I",len(names))+art)
        Path("assets/fauna-sfx.bin").write_bytes(b"F16A"+struct.pack("<I",len(sound_ids))+pcm)
        Path("fauna_data.h").write_text(header, encoding="utf-8")
        print(f"{len(names)} imagens e {len(sound_ids)} WAV validados")


if __name__ == "__main__":
    bake(sys.argv[1])
