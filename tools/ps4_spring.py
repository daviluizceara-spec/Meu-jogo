"""Keep only layers used by the regional renderer in the PS4 NAS2 stream."""
from pathlib import Path
import struct
import zlib

source = Path("assets/nascente.bin")
target = source.with_suffix(".zbin")
temp = target.with_suffix(".zbin.tmp")
# The stand-alone 01.20 preview uses the old panoramas. Gallery supplies
# their replacement in the shipping game. Layer 30 is baked by ps4_terrain.cpp.
with source.open("rb") as src:
    magic, count = struct.unpack("<4sI",src.read(8))
    if magic != b'NAS2':
        raise ValueError("Invalid NAS2")
    keep = []
    for _ in range(count):
        header = src.read(56)
        name,w,h,x,y,layer,n = struct.unpack('<32s6i',header)
        raw = src.read(w*h*n*(1 if layer == 45 else 4))
        if layer not in (0,10,18,30):
            keep.append(header+raw)
    grid = src.read()
    if len(grid)!=240*180:
        raise ValueError("Unexpected grid size")
    stream=struct.pack('<4sI',magic,len(keep))+b''.join(keep)+grid
with temp.open("wb") as out:
    for i in range(0,len(stream),256*1024):
        raw=stream[i:i+256*1024]
        packed=zlib.compress(raw,9)
        out.write(struct.pack("<III",len(raw),len(packed),zlib.adler32(raw)))
        out.write(packed)
temp.replace(target)
print("NAS2",len(keep),"active layers,",len(stream),"decoded bytes")

# Same bounded reader for the console interface and Guardian.
for name in ('guardian','interface'):
    source=Path('assets')/('interface-ps4.bin' if name=='interface' else name+'.bin')
    target=Path('assets')/(name+'.zbin')
    with source.open('rb') as rawfile, target.open('wb') as out:
        while True:
            raw=rawfile.read(256*1024)
            if not raw: break
            packed=zlib.compress(raw,9)
            out.write(struct.pack('<III',len(raw),len(packed),zlib.adler32(raw)))
            out.write(packed)
