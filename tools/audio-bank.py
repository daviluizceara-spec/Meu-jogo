"""Prepare the smaller playback bank from original Travessia assets."""
from pathlib import Path
import os
import re
import subprocess
import struct
import wave

audio = Path("audio")
original = audio / "nascente"
out = audio / "runtime"
out.mkdir(exist_ok=True)


def export(source, target, options):
    if target.exists() and target.stat().st_mtime >= max(source.stat().st_mtime, Path(__file__).stat().st_mtime):
        return
    temporary = target.with_suffix(f"{target.suffix}.{os.getpid()}.tmp")
    subprocess.run(
        ["ffmpeg", "-v", "error", "-y", "-i", str(source), "-vn", *options, str(temporary)],
        check=True,
    )
    os.replace(temporary, target)


# Store the original 48 kHz music master unchanged when no alternate take is
# supplied. A tiny index holds six sample-accurate sections of the score bank.
def pcm48(source):
    with wave.open(str(source), "rb") as handle:
        if (handle.getframerate(), handle.getnchannels(), handle.getsampwidth()) != (48000, 2, 2):
            raise ValueError(f"Expected 48 kHz PCM16 stereo score: {source}")
        result = handle.readframes(handle.getnframes())
    if len(result) < 48000 * 4 * 3:
        raise ValueError(f"Score must have at least three seconds: {source}")
    return result


master = pcm48(original / "musica/nascente_tema_loop.wav")
score_data = bytearray(master)
sections = [(0, 62000), (7300, 31800), (24600, 52700), (34800, 61700),
            (950, 27400), (26700, 61300)]
names = ["nascente", "xisto", "raizes", "ecos", "santuario", "guardiao"]
directory = bytearray(b"TRSC\x01\x00\x06\x00")
for name, (start, end) in zip(names, sections):
    replacement = audio / "trilhas" / f"{name}.wav"
    if replacement.exists():
        take = pcm48(replacement)
        first = len(score_data) // 4
        last = first + len(take) // 4
        score_data.extend(take)
    else:
        first, last = start * 48, end * 48
        if last * 4 > len(master):
            raise ValueError(f"Section exceeds the source length: {name}")
    directory.extend(struct.pack("<II", first, last))
score = out / "score.pcm"
final_score = directory + score_data
if not score.exists() or score.read_bytes() != final_score:
    tmp_score = score.with_suffix(f".{os.getpid()}.tmp")
    tmp_score.write_bytes(final_score)
    os.replace(tmp_score, score)

for name in ("caverna", "agua"):
    export(original / f"ambiente/{name}_loop.wav", out / f"{name}.wav",
           ["-af", "aresample=resampler=soxr:precision=28", "-ar", "24000", "-ac", "2",
            "-c:a", "pcm_s16le", "-fflags", "+bitexact", "-f", "wav"])

for name in ("vento", "brasas", "manto", "gota"):
    source = audio / "originais" / f"{name}.wav"
    if source.exists():
        export(source, out / f"{name}.wav",
               ["-af", "aresample=resampler=soxr:precision=28", "-ar", "24000", "-ac", "2",
                "-c:a", "pcm_s16le", "-fflags", "+bitexact", "-f", "wav"])

voices = []
for item in sorted((audio / "vozes").glob("*.wav")):
    match = re.fullmatch(r"([0-3])_([a-z0-9_]+)_([12])", item.stem)
    if not match:
        raise ValueError(f"Invalid narrative cue name: {item.name}")
    voices.append(" ".join(match.groups()) + "\n")
manifest = out / "vozes.txt"
expected = "# person node page\n" + "".join(voices)
if not manifest.exists() or manifest.read_text() != expected:
    manifest.write_text(expected)
