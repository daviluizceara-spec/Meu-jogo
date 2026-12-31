"""Import the authored V2 assets. Keep the original music compressed in Git."""
import hashlib
import io
import json
from pathlib import Path, PurePosixPath
import struct
import subprocess
import sys
import zlib
from zipfile import ZipFile
import wave
from PIL import Image

root = Path("assets")
root.mkdir(exist_ok=True)
audio = Path("audio/guardiao-v2")
audio.mkdir(exist_ok=True)
def ticks(ms):
    return (ms * 120 + 500) // 1000

def pcm():
    with Path("assets/forgotten-score.pcm").open("wb") as out:
        for name in ("music_fase1", "music_fase2"):
            subprocess.run(["ffmpeg", "-nostdin", "-loglevel", "error", "-i",
                            str(audio/(name+".ogg")), "-ar", "48000", "-ac", "2",
                            "-f", "s16le", "-"],stdout=out,check=True)

    water=subprocess.check_output(["ffmpeg","-nostdin","-loglevel","error","-i",
                                  str(audio/"agua_ambiente.ogg"),"-ar","24000","-ac","2","-f","s16le","-"])
    with wave.open("assets/forgotten-water.wav","wb") as out:
        out.setparams((2,2,24000,0,"NONE",""))
        out.writeframes(water)

if len(sys.argv)==1:
    pcm()
    sys.exit()

with ZipFile(sys.argv[1]) as z:
    def read(row):
        path = PurePosixPath(row["path"])
        assert not path.is_absolute() and ".." not in path.parts
        data=z.read(str(path))
        assert hashlib.sha256(data).hexdigest()==row["sha256"], path
        return data

    manifest=json.loads(z.read("manifest.json"))
    timeline=json.loads(z.read(manifest["cinematica"]))
    assert manifest["revision"]=="V2" and manifest["boss"]["id"]=="guardiao_esquecido"
    a=manifest["arena"]
    water=a["animated_water"]
    rows=manifest["frames"]+a["layers"]+water["frames"]+manifest["vfx"]
    assert len(rows)==67
    read(manifest["ui"]["frame"])
    read(manifest["cinematic_preview"])
    names={r["id"]:i for i,r in enumerate(rows)}
    assert len(names)==len(rows)
    with (root/"forgotten-art.bin").open("wb") as out:
        out.write(struct.pack("<4sI",b"G17V",len(rows)))
        for row in rows:
            with Image.open(io.BytesIO(read(row))) as image:
                w,h=image.size
                assert [w,h]==row["size"]
                px,py=row.get("pivot_px",[u*s for u,s in zip(row.get("pivot_normalized",[0,0]),(w,h))])
                image=image.convert("RGBA")
                left,top,right,bottom=image.getchannel("A").getbbox()
                if row in a["layers"]: left,top,right,bottom=0,0,w,h
                cropped=image.crop((left,top,right,bottom))
                flat=getattr(cropped,"get_flattened_data",cropped.getdata)
                pixels=bytearray()
                for r,g,b,alpha in flat():
                    pixels.extend(((b*alpha+127)//255,(g*alpha+127)//255,(r*alpha+127)//255,alpha))
            packed=zlib.compress(pixels,7)
            out.write(struct.pack("<HHffBI",*cropped.size,px-left,py-top,0,len(packed)))
            out.write(packed)
    h=["#pragma once","// Generated from the V2 manifest and timeline.","namespace Forgotten {"]
    h.append("enum Image {"+", ".join(("img_"+k.replace(".","_"))+"="+str(v) for k,v in names.items())+", Images};")
    h.append("struct Clip { int frames[6], ends[6], n, active, recover; bool loop; };")
    for name,clip in manifest["animations"].items():
        assert len(clip["frames"])==len(clip["durations_ms"])<=6
        ends=[0]
        for ms in clip["durations_ms"]: ends.append(ends[-1]+ms)
        markers=clip.get("markers",{})
        entry=markers.get("active",markers.get("spawn_projectile",[0]))[0]
        recovery=markers.get("recovery",[len(clip["frames"])])[0]
        seq=",".join(str(names[i]) for i in clip["frames"])
        ends_csv=",".join(str(ticks(i)) for i in ends[1:])
        h.append(f"constexpr Clip {name}{{{{{seq}}},{{{ends_csv}}},{len(clip['frames'])},{ticks(ends[entry])},{ticks(ends[recovery])},{str(clip['loop']).lower()}}};")
    for scene,content in timeline.items():
        if isinstance(content,dict):
            h.append(f"constexpr int {scene}End={ticks(content['duration_ms'])};")
            for idx,event in enumerate(content["events"]):
                h.append(f"constexpr int {scene}{idx}={ticks(event['at_ms'])};")
    h.append("struct Water {int x,y,w,h,offset,opacity;};")
    h.append("constexpr Water falls[]={")
    for w in water["instances"]:
        h.append("{"+",".join(map(str,w["rect_px"]+[ticks(w["phase_offset_ms"]),round(w["opacity"]*256)]))+"},")
    h.append("};")
    h.append(f"constexpr int flowTicks={ticks(water['frame_duration_ms'])};")
    sfx=[r for r in manifest["audio"] if not r["loop"]]
    h.append("enum SoundId {"+",".join("snd_"+r["id"] for r in sfx)+", Sounds};")
    with (root/"forgotten-sfx.bin").open("wb") as out:
        out.write(struct.pack("<4sI",b"G17A",len(sfx)))
        for row in manifest["audio"]:
            data=read(row)
            if row["loop"]:
                (audio/(row["id"]+".ogg")).write_bytes(data)
            else:
                with wave.open(io.BytesIO(data)) as clip:
                    assert clip.getframerate()==48000 and clip.getnchannels()==1 and clip.getsampwidth()==2
                    samples=clip.getnframes()
                    pcm_data=clip.readframes(samples)
                out.write(struct.pack("<I",samples))
                out.write(pcm_data)
    h.append("}")
    Path("forgotten_data.h").write_text("\n".join(h)+"\n")
    print(f"{len(rows)} imagens, {len(manifest['animations'])} sequências, {len(sfx)} efeitos e 3 loops validados")
pcm()
