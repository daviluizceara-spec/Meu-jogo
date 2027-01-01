"""Validate and bake the supplied 1.10 pack. Pass its extracted corda directory."""
from pathlib import Path
import hashlib
import json
import struct
import sys
import zlib
from PIL import Image

base=Path(sys.argv[1])
art=json.loads((base/"manifesto_arte.json").read_text())["assets"]
anim=json.loads((base/"manifesto_animacao.json").read_text())
mech=json.loads((base/"manifesto_mecanismos.json").read_text())
assert len(art)==48 and len(anim["clips"])==8 and len(mech["entities"])==4
sizes=anim["rig"]["part_dimensions_px"]
bank=[]
names=[]
for a in art:
    f=(base.parent/a["path"]).resolve()
    assert base.resolve() in f.parents and hashlib.sha256(f.read_bytes()).hexdigest()==a["sha256"]
    im=Image.open(f).convert("RGBA")
    assert list(im.size)==a["size"] and list(im.getchannel("A").getbbox())==a["alpha_bounds"]
    category,key=a["id"].split(".")[1:]
    if category=="poses":
        continue
    left,top,right,bottom=a["alpha_bounds"]
    x,y=a["pivot_px"]
    im=im.crop((left,top,right,bottom)).convert("RGBa")
    x-=left
    y-=top
    if category=="rig":
        w,h=[3*v for v in sizes[key]]
        x*=w/im.width
        y*=h/im.height
        im=im.resize((w,h),Image.Resampling.LANCZOS)
    if key=="ponte":
        x,y=0,im.height*.18
    elif key=="portao":
        y=im.height
    elif key=="corda_segmento":
        im=im.resize((160,20),Image.Resampling.LANCZOS)
        x,y=80,10
    r,g,b,alpha=im.split()
    stream=zlib.compress(Image.merge("RGBA",(b,g,r,alpha)).tobytes(),7)
    bank.append(struct.pack("<HHffBI",*im.size,x,y,0,len(stream))+stream)
    names.append(key)
assert len(names)==len(set(names))==36
Path("assets/corda.bin").write_bytes(struct.pack("<4sI",b"CRD1",len(bank))+b"".join(bank))
Path("corda_data.h").write_text("#pragma once\nnamespace Rope {\nenum ArtId {\n    "+", ".join(names)+", Count\n};\n}\n")
print("48 assets validated; 36 runtime parts; 12 reference poses kept out of the build")
