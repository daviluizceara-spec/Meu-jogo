"""Package the approved NAS2 losslessly for SpringStream, without changing the PC source."""
from pathlib import Path
import struct
import zlib

source = Path("assets/nascente.bin")
target = source.with_suffix(".zbin")
temp = target.with_suffix(".zbin.tmp")
with source.open("rb") as src, temp.open("wb") as out:
    if src.read(4) != b"NAS2":
        raise ValueError("Invalid NAS2")
    src.seek(0)
    while raw := src.read(256 * 1024):
        packed = zlib.compress(raw, 9)
        out.write(struct.pack("<III", len(raw), len(packed), zlib.adler32(raw)))
        out.write(packed)
temp.replace(target)
