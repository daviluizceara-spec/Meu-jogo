"""Cook only compatible 1.12.1 clips; leave the published sprite banks available as fallbacks."""
from pathlib import Path
from PIL import Image, ImageChops
import hashlib
import json
import struct
import sys
import zlib

source = Path(sys.argv[1])
manifest = json.loads((source/"manifesto_animacoes_1121.json").read_text())
clips = manifest["clips"]
for pose in json.loads((source/"manifesto_poses_novas.json").read_text())["assets"]:
    path = source/pose["path"]
    assert hashlib.sha256(path.read_bytes()).hexdigest()==pose["sha256"], path
    with Image.open(path) as art:
        assert list(art.size)==pose["size"] and list(art.convert("RGBA").getbbox())==pose["alpha_bounds"], path

groups = {
    "enemies":[f"{name}.{state}" for name in ("casco","saltador","esporideo","vigia")
               for state in ("idle","walk","hurt","defeat")]+["vigia.attack"],
    "guard":[f"guardiao.{phase}{state}" for phase in ("","phase2.") for state in ("idle","walk","hurt")],
    "fauna":["fauna.lagarto.idle","fauna.lagarto.flee","fauna.ave.perch","fauna.ave.flight",
             "fauna.mariposa.flight","fauna.original.mariposa.voo","fauna.original.mariposa.pouso","player.wake"],
}

for kind, selections in groups.items():
    with Path(f"assets/anim-{kind}.bin").open("wb") as bank:
        bank.write(b"ANI1"+struct.pack("<I",len(selections)))
        for name in selections:
            c=clips[name]
            pages=[]
            for p in c["pages"]:
                path=source/p["path"]
                assert hashlib.sha256(path.read_bytes()).hexdigest()==p["sha256"], path
                art=Image.open(path).convert("RGBA")
                assert list(art.size)==p["size"]
                pages.append(art)
            frames=c["frames"]
            if len(frames)>16 and name!="vigia.attack":
                frames=frames[::2]
                if not c["loop"] and frames[-1]!=c["frames"][-1]:frames.append(c["frames"][-1])
            bank.write(struct.pack("<I",len(frames)))
            for f in frames:
                art=pages[f["page"]]
                x,y,w,h=f["rect"]
                assert x>=2 and y>=2 and x+w<=art.width-2 and y+h<=art.height-2
                crop=art.crop((x,y,x+w,y+h))
                r,g,b,a=crop.split()
                data=zlib.compress(Image.merge("RGBA",(ImageChops.multiply(b,a),ImageChops.multiply(g,a),
                                  ImageChops.multiply(r,a),a)).tobytes(),9)
                px,py=c["pivot_px"]
                bank.write(struct.pack("<HHffBI",w,h,px,py,0,len(data))+data)
