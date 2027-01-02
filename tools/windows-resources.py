"""Create the index for losslessly compressed game data in the Windows build."""
from pathlib import Path
import zlib

paths = [
    "assets/fauna-art.bin", "assets/fauna-sfx.bin", "assets/combat-vfx.bin", "assets/combat-sfx.bin", "assets/interativos.bin", "assets/npc.bin", "assets/interface.bin", "assets/motion.bin",
    "assets/forgotten-art.bin", "assets/forgotten-sfx.bin", "assets/forgotten-water.wav", "assets/forgotten-score.pcm", "assets/calcario.bin", "assets/xisto.bin", "assets/region.bin", "assets/spring-props.bin", "assets/nascente.bin", "audio/whoosh.pcm", "audio/impact.pcm", "ldtk/Ruinas-do-Silencio.ldtk",
]
obsolete = {"fauna-art", "combat-vfx", "forgotten-art", "interativos", "npc"}
paths = [p for p in paths if Path(p).stem not in obsolete]
paths.extend(p.as_posix() for p in sorted(Path("assets").glob("lua-*.bin")))
paths.extend(("assets/vivo-art.bin","assets/corda.bin","assets/prologo.bin"))
paths.extend(p.as_posix() for p in sorted(Path("assets").glob("anim-*.bin")))
paths.extend(p.as_posix() for p in sorted(Path("assets/vivo").glob("*.wav")))
paths.extend(p.as_posix() for p in sorted(Path("assets/regions").glob("*.jpg")))
tracks = sorted(Path("audio/nascente/efeitos").glob("*.wav"))
if len(tracks) != 12:
    raise ValueError("Incomplete original Travessia effects bank")
paths.extend(p.as_posix() for p in tracks)
paths.extend(p.as_posix() for p in sorted(p for p in Path("audio/runtime").iterdir() if p.suffix in (".wav", ".pcm", ".txt")))
paths.extend(p.as_posix() for p in sorted(Path("audio/vozes").glob("*.wav")))
if "audio/runtime/score.pcm" not in paths:
    raise ValueError("Run tools/audio-bank.py first")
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
        mapped = name.startswith(("assets/forgotten-","assets/lua-","assets/vivo")) or name in ("audio/runtime/score.pcm", "assets/region.bin", "assets/prologo.bin", "assets/fauna-art.bin", "assets/fauna-sfx.bin", "assets/combat-vfx.bin", "assets/combat-sfx.bin") or name.endswith(".jpg")
        packed = raw if mapped else zlib.compress(raw, 9)
        rows.append(
            f'    {{"{name}", {out.tell()}, {len(packed)}, {len(raw)}, {zlib.adler32(raw)}u, {str(mapped).lower()}}},'
        )
        out.write(packed)
index.write_text("static const Resource gameData[] = {\n" + "\n".join(rows) + "\n};\n")
