"""Review the user's borderless sheet. The exported PNGs are pose references."""
import argparse
import json
from pathlib import Path
from PIL import Image, ImageDraw

# Silhouette boundaries measured on 04_prancha_sem_textos.png at native size.
# These are pose ranges, never an evenly spaced atlas. An overlapping image can
# remain quarantined in a crop; none of these pixels are consumed by the engine.
groups = (
    ("idle", 10, 170, [10,126,225,321,420,525,632], [], []),
    ("corrida", 10, 170, [673,799,920,1024,1135,1243,1343,1447,1554,1658,1764], [], [8,9]),
    ("freio", 214, 362, [8,98,178,258,332,463], [4,5], []),
    ("salto", 174, 366, [494,596,677,757,833,919,998,1085], [], [3,5]),
    ("queda", 227, 364, [1114,1196,1267,1332,1405], [], [3,4]),
    ("aterrissagem", 239, 365, [1424,1516,1597,1671,1759], [1,2,4], [3]),
    ("dash", 418, 547, [10,114,229,319,408,510], [3,4,5], [2]),
    ("esquiva", 423, 549, [509,594,678,753,822,890,959], [4,5], [3,6]),
    ("deslize", 398, 550, [969,1032,1092,1156,1220,1282], [1,2,3,4,5], []),
    ("salto_parede", 385, 553, [1298,1381,1447,1516,1584,1648,1704,1773], [], [5,6,7]),
    ("dano", 584, 721, [11,101,181,268,364,466], [], [4]),
    ("cura", 581, 725, [485,573,656,745,831,932,1019,1107,1188,1270], [4,5,6,7], []),
    ("interacao", 593, 720, [1300,1402,1495,1585,1666,1753], [], [1,5]),
    ("derrota", 752, 886, [9,117,226,334,467,598,723,850,980,1115,1257],
     [8,9,10], [5,6,7]),
)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("image", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    image = Image.open(args.image)
    if image.mode != "RGBA" or image.size != (1774, 887):
        raise ValueError("Expected the supplied borderless reference at 1774 × 887")
    out = args.output
    out.mkdir(parents=True, exist_ok=True)
    sheet = Image.new("RGB", (1200, 138 * len(groups)), "#202531")
    ink = ImageDraw.Draw(sheet)
    rows = []
    for row, (action, y0, y1, cuts, embedded, rebuild) in enumerate(groups):
        ink.text((12, row*138+58), action, fill="#efd9be")
        last = []
        for i, (x0, x1) in enumerate(zip(cuts, cuts[1:]),1):
            pose = image.crop((x0, y0, x1, y1))
            alpha = pose.getchannel("A").point(lambda a: 0 if a < 14 else a)
            pose.putalpha(alpha)
            trim = alpha.point(lambda a: 255 if a >= 60 else 0).getbbox()
            if not trim:
                raise ValueError((action, i))
            pose = pose.crop(trim)
            # Foot-registration estimate for visual review. Airborne root and
            # ground contacts are authored in rig/world coordinates separately.
            status = "B" if i in embedded else "R" if i in rebuild else "G"
            # One common ratio within each action preserves the crouch and stretch.
            last.append((i,pose,trim,status,[x0,y0,x1,y1]))
        ratio = min(.83,95/max(p.height for _,p,_,_,_ in last))
        for i, pose, trim, status, source in last:
            mask_x = (pose.width*3)//5
            if action in {"salto","queda","dash","salto_parede","esquiva"}:
                axis_y=pose.height*4//5
            else:
                axis_y=pose.height-1
            entry = dict(action=action, frame=i, box=source, trim=list(trim),
                         review_scale=round(ratio,4), reference_anchor=[mask_x,axis_y], status=status)
            rows.append(entry)
            sprite = pose.resize((max(1,round(pose.width*ratio)),max(1,round(pose.height*ratio))),
                                 Image.Resampling.LANCZOS)
            # This is the normalized reference; it is not a gameplay pivot.
            x=110+(i-1)*105
            y=row*138+112-round(axis_y*ratio)
            sheet.paste(sprite,(x+52-round(mask_x*ratio),y),sprite)
            ink.text((x+41,row*138+117),f"{i:02} {status}",
                     fill={"G":"#9fceb6","R":"#f0c282","B":"#e9978c"}[status])
            pose.save(out/f"{action}-{i:02}.png")
    sheet.save(out/"revisao.jpg",quality=87,optimize=True)
    (out/"quadros.json").write_text(json.dumps(rows,ensure_ascii=False,separators=(",",":")),encoding="utf-8")
    print(len(rows), "pose crops", {key:sum(p["status"]==key for p in rows) for key in "GRB"})


if __name__ == "__main__":
    main()
