"""Extract shared props without changing the original NAS2 artwork."""
from pathlib import Path
import struct

source = Path("assets/nascente.bin")
target = Path("assets/spring-props.bin")
props = {b"luz_banco", b"banco_a", b"balsa_ativa", b"balsa_travada"}

with source.open("rb") as f:
    magic, count = struct.unpack("<4sI", f.read(8))
    if magic != b"NAS2" or not 0 < count <= 320:
        raise ValueError("Invalid NAS2")
    shared = {}
    for _ in range(count):
        header = f.read(56)
        name, w, h, _, _, layer, frames = struct.unpack("<32s6i", header)
        name = name.split(b"\0", 1)[0]
        length = w * h * frames * (1 if layer == 45 else 4)
        if length <= 0 or f.tell() + length > source.stat().st_size:
            raise ValueError("Invalid NAS2 record")
        if name in props:
            shared[name] = header + f.read(length)
        else:
            f.seek(length, 1)
    if props != shared.keys():
        raise ValueError("Missing shared NAS2 props")
data = struct.pack("<4sI", b"PRP1", len(shared)) + b"".join(shared.values())
if not target.exists() or target.read_bytes() != data:
    temp = target.with_suffix(".tmp")
    temp.write_bytes(data)
    temp.replace(target)
