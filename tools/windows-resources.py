"""Create the index for losslessly compressed game data in the Windows build."""
from pathlib import Path
import zlib

paths = [
    "assets/interativos.bin", "assets/npc.bin", "assets/vespera.bin", "assets/interface.bin", "assets/nacar.bin", "assets/motion.bin",
    "assets/guardian.bin", "assets/calcario.bin", "assets/xisto.bin", "assets/region.bin", "assets/nascente.bin", "audio/whoosh.pcm", "audio/impact.pcm", "ldtk/Ruinas-do-Silencio.ldtk",
]
tracks = sorted(Path("audio/nascente").glob("*/*.wav"))
if len(tracks) != 15:
    raise ValueError("Incomplete Nascente audio bank")
paths.extend(p.as_posix() for p in tracks)
output = Path("build/windows-data.bin")
index = Path("build/windows-data.h")
if all(t.exists() for t in (output, index)) and min(t.stat().st_mtime for t in (output, index)) > max(
    Path(p).stat().st_mtime for p in paths + [__file__]
):
    raise SystemExit

rows = []
with output.open("wb") as out:
    for name in paths:
        raw = Path(name).read_bytes()
        packed = zlib.compress(raw, 9)
        rows.append(f'    {{"{name}", {out.tell()}, {len(packed)}, {len(raw)}, {zlib.adler32(raw)}u}},')
        out.write(packed)
index.write_text("static const Resource gameData[] = {\n" + "\n".join(rows) + "\n};\n")
