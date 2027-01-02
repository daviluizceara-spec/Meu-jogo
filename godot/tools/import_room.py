"""Convert the Nascente LDtk and selected 01.70 sprite banks to Godot.
Usage from the repository root: python godot/tools/import_room.py (with Pillow).
"""
from pathlib import Path
import json
import re
import shutil
import struct
import sys
import wave
import zlib
from PIL import Image

root = Path("godot")
art = root/"art"
def rgba(raw,w,h):
    b=bytearray(raw)
    for i in range(0,len(b),4):
        x,y,z,a=b[i:i+4]
        if a:
            b[i:i+3]=bytes(min(255,(c*255+a//2)//a) for c in (z,y,x))
    return Image.frombytes("RGBA",(w,h),bytes(b))

def atlas(filename):
    raw=Path(filename).read_bytes(); pos=8; index=[]
    for _ in range(struct.unpack_from("<I",raw,4)[0]):
        width,height,x,y,_,n=struct.unpack_from("<HHffBI",raw,pos)
        pos+=17
        index.append((width,height,x,y,pos,n))
        pos+=n
    def frame(i):
        width,height,x,y,offset,n=index[i]
        return rgba(zlib.decompress(raw[offset:offset+n]),width,height),(x,y)
    return frame

lua=atlas("assets/lua-art.bin")
names=re.findall(r"\b\w+\b",Path("lua_data.h").read_text().split("enum Frame {")[1].split("};")[0])

def save(im,p):
    path=art/(p+".png");path.parent.mkdir(exist_ok=True,parents=True);im.save(path,optimize=True)
    return "res://art/"+p+".png"

def cp(source,target):
    dest=art/target;dest.parent.mkdir(exist_ok=True,parents=True);shutil.copyfile(source,dest)
    return "res://art/"+target

def lua_im(name):
    return lua(names.index(name))[0]

def frames(name,bank,clips,scale):
    ext=[]; animations=[]
    for state,seq,fps,loop in clips:
        ids=[]
        for i in seq:
            path=f"res://art/{name}/{i}.png"
            if path not in ext:
                im,pivot=bank(i); target=Image.new("RGBA",(480,400))
                im=im.resize((round(im.width*scale),round(im.height*scale)),Image.Resampling.LANCZOS)
                target.alpha_composite(im,(round(240-pivot[0]*scale),round(350-pivot[1]*scale)))
                ext.append(save(target,f"{name}/{i}"))
            ids.append(ext.index(path)+1)
        keys=", ".join('{"duration": 1.0, "texture": ExtResource("%d")}'%i for i in ids)
        animations.append('{"frames": [%s], "loop": %s, "name": &"%s", "speed": %.2f}'%(keys,str(loop).lower(),state,fps))
    (root/f"actors/{name}_frames.tres").write_text('[gd_resource type="SpriteFrames" format=3]\n\n'+
        '\n'.join(f'[ext_resource type="Texture2D" path="{p}" id="{i+1}"]' for i,p in enumerate(ext))+
        '\n\n[resource]\nanimations = ['+',\n'.join(animations)+']\n')

hero = [
    ("idle", "idle_00 idle_01 idle_02 idle_03 idle_02 idle_01", 5, True),
    ("walk", "walk_00 walk_01 walk_02 walk_03", 9, True),
    ("run", "run_00 run_01 run_02 run_03", 13, True),
    ("brake", "run_03 land_00 land_01", 20, False),
    ("rise", "jump_takeoff jump_rise", 14, False),
    ("fall", "jump_apex jump_fall", 12, False),
    ("land", "land_00 land_01", 18, False),
    ("dash", "jump_takeoff dash jump_fall", 22, False),
    ("dodge", "crouch dodge land_00 land_01", 22, False),
    ("wall", "wall_slide wall_slide_alt", 7, True),
    ("wall_jump", "wall_push wall_jump jump_rise", 16, False),
    ("pogo", "down_strike pogo_rebound jump_rise", 20, False),
    ("hurt", "hurt_00 hurt_01", 10, False),
    ("death", "hurt_00 defeat", 10, False),
    ("heal", "heal_start heal_hold heal_end", 4, False),
    ("charge", "crouch attack_windup", 8, False),
    ("stand", "attack_windup attack_strike attack_follow attack_recover", 12, False),
    ("moving", "run_03 attack_strike attack_follow attack_recover", 12, False),
    ("air", "jump_rise attack_strike attack_follow jump_fall", 12, False),
    ("up", "up_windup up_strike up_extend up_recover", 12, False),
    ("down", "down_windup down_strike down_recover jump_fall", 12, False),
    ("low", "crouch attack_strike down_recover attack_recover", 12, False),
    ("return", "attack_follow attack_strike up_extend attack_recover", 12, False),
    ("finish", "down_windup attack_strike attack_follow land_00", 12, False),
    ("air_return", "jump_apex attack_follow up_extend jump_fall", 12, False),
    ("charged", "crouch attack_strike attack_follow attack_recover", 12, False),
    ("counter", "dodge up_strike up_extend attack_recover", 12, False),
]

def hero_atlas():
    cells = list(dict.fromkeys(frame for _, clip, _, _ in hero for frame in clip.split()))
    ext, regions = [], []
    for start in range(0, len(cells), 20):
        page = cells[start:start+20]
        sheet = Image.new("RGBA", (1920, 400*((len(page)+3)//4)))
        for i, name in enumerate(page):
            im, pivot = lua(names.index("Hero_"+name))
            im = im.resize((round(im.width*.85), round(im.height*.85)), Image.Resampling.LANCZOS)
            cell = Image.new("RGBA", (480,400))
            cell.alpha_composite(im, (round(240-pivot[0]*.85), round(350-pivot[1]*.85)))
            x, y = i%4*480, i//4*400
            sheet.paste(cell, (x,y))
            regions.append(f'[sub_resource type="AtlasTexture" id="{name}"]\natlas = ExtResource("{start//20}")\nregion = Rect2({x}, {y}, 480, 400)\nfilter_clip = true')
        path = save(sheet, f"hero_atlas/page_{start//20}")
        ext.append(f'[ext_resource type="Texture2D" path="{path}" id="{start//20}"]')
    clips = []
    for name, sequence, speed, loop in hero:
        keys = ", ".join('{"duration": 1.0, "texture": SubResource("%s")}' % frame for frame in sequence.split())
        clips.append('{"frames": [%s], "loop": %s, "name": &"%s", "speed": %.2f}' % (keys, str(loop).lower(), name, speed))
    (root/"actors/hero_frames.tres").write_text("\n\n".join(
        ['[gd_resource type="SpriteFrames" format=3]', *ext, *regions,
         '[resource]\nanimations = ['+',\n'.join(clips)+']'])+'\n')

def stamped_bank(filename, header, symbols, selected, folder):
    raw = Path(filename).read_bytes()
    tag, count = struct.unpack_from("<4sI", raw)
    assert tag == header and count == len(symbols), filename
    pos, pivots = 8, {}
    for name in symbols:
        w,h,x,y,_,n = struct.unpack_from("<HHffBI", raw, pos)
        pos += 17
        if name in selected:
            save(rgba(zlib.decompress(raw[pos:pos+n]),w,h),folder+"/"+name)
            pivots[name] = [x,y]
        pos += n
    assert pos == len(raw)
    return pivots

def combat_audio():
    raw = Path("assets/combat-sfx.bin").read_bytes()
    tag, count = struct.unpack_from("<4sI", raw)
    names = enum_names("combat_fx_data.h", "enum class Clip")
    assert tag == b"C14A" and count == len(names)
    pos = 8
    folder = art/"hero_sfx"
    folder.mkdir(exist_ok=True)
    selected = {"slash_light","slash_heavy","slash_up","slash_down","slash_charged",
                "hit_wood","hit_armor","dash","dodge","dodge_perfect","magic_release","player_damage"}
    for name in names:
        frames, = struct.unpack_from("<I", raw, pos)
        pos += 4
        if name in selected:
            with wave.open(str(folder/(name+".wav")), "wb") as sound:
                sound.setparams((1,2,48000,frames,"NONE","not compressed"))
                sound.writeframes(raw[pos:pos+frames*2])
        pos += frames*2
    assert pos == len(raw)

def enum_names(filename, enum):
    text = Path(filename).read_text().split(enum)[1].split("{",1)[1].split("Count")[0]
    return re.findall(r"\b\w+\b", text)

hero_atlas()
rope_pivots = stamped_bank("assets/corda.bin", b"CRD1", enum_names("corda_data.h","enum ArtId"),
             set("cabeca torso manto_cauda manto_painel braco antebraco mao_fechada mao_aberta coxa canela bota bainha ancora_teto gancho corda_segmento roldana_roda".split()),"rope")
(art/"rope/pivots.json").write_text(json.dumps(rope_pivots,indent=2)+'\n')
stamped_bank("assets/lua-combat.bin", b"C14V", enum_names("combat_fx_data.h","enum class Sprite"),
             set("slash_light slash_heavy slash_crescent hit_spark dodge_twist dash_distortion lume_flare parry_ring".split()),"hero_fx")
combat_audio()
if "--hero-only" in sys.argv:
    sys.exit()

room = next(r for r in json.loads(Path("ldtk/Ruinas-do-Silencio.ldtk").read_text())["levels"] if r["identifier"]=="A_Nascente")
w,h = room["pxWid"],room["pxHei"]
layer = next(l for l in room["layerInstances"] if l["__identifier"]=="Collision")
grid, cols, step = layer["intGridCsv"],layer["__cWid"],layer["__gridSize"]
points = next(l for l in room["layerInstances"] if l["__identifier"]=="Pontos")["entityInstances"]
(root/"scenes/markers.json").write_text(json.dumps([
    {"feature":p["__identifier"], "iid":p["iid"], "px":p["px"]} for p in points],indent=2))

fauna=atlas("assets/lua-fauna.bin")
frames("casco",fauna,[("idle",[0,1,0,2],4,True),("walk",[4,5,6,7],8,True),("windup",[8,9],4.8,False),
      ("attack",[10],8,False),("recover",[11,1,0],7.4,False),("hurt",[12,13],10,False),("death",[14,15],4.6,False)],.96)

npc=Path("assets/lua-npc.bin").read_bytes();size,n=struct.unpack_from("<II",npc,4); raw=zlib.decompress(npc[12:12+n])
assert size==len(raw) and npc[:4]==b"NPC3"
side=182
for index,name in [(0,"idle"),(2,"talk"),(4,"work")]:
    stride=side*side*4;save(rgba(raw[index*stride:(index+1)*stride],side,side),"npc/"+name)
for i,name in enumerate(("neutral","attentive","solemn")):
    start=side*side*4*6+i*218*218*4;save(rgba(raw[start:start+218*218*4],218,218),"npc/"+name)
story=json.loads(Path("npc/narrativa/dialogos_pt_BR.json").read_text())
(root/"scenes/peregrino.json").write_text(json.dumps(story["npcs"][0],indent=2,ensure_ascii=False))

boxes=[]; previous={}
for y in range(h//step):
    current={}; x=0
    while x<cols:
        start=x; v=grid[y*cols+x];x+=1
        while x<cols and grid[y*cols+x]==v:x+=1
        if not v:continue
        key=(start,x,v)
        if v==1 and key in previous:
            box=previous[key];box[3]+=step
        else:
            box=[start*step,y*step,(x-start)*step,step,v];boxes.append(box)
        current[key]=box
    previous=current

tile=lua_im("material_arquitetura").convert("RGB")
tile=tile.resize((round(tile.width*1.5),round(tile.height*1.5)),Image.Resampling.BILINEAR)
fill=Image.new("RGB",(w,h))
for y in range(0,h,tile.height):
    for x in range(0,w,tile.width):fill.paste(tile,(x,y))
terrain=Image.new("RGBA",(w,h))
floor=lua_im("arquitetura_piso_continuo");support=lua_im("terreno_calcario_arco_ponte")
for x,y,width,height,v in boxes:
    if v==2 and width>=112:
        mid=(x+width//2)//step
        end=next((i*step for i in range(y//step+1,h//step) if grid[i*cols+mid]),h)
        drop=end-y
        if 58<=drop<=1120:
            size=min(width*4//5,620)
            terrain.alpha_composite(support.resize((size,drop)),(x+(width-size)//2,y))
for x,y,width,height,v in boxes:
    if v==1:terrain.paste(fill.crop((x,y,x+width,y+height)),(x,y))
for y in range(step,h,step):
    off=y//step*cols;x=0
    while x<cols:
        v=grid[off+x];start=x
        if not v or (v==1 and grid[off+x-cols]==1):x+=1;continue
        x+=1
        while x<cols and grid[off+x]==v and (v==2 or grid[off+x-cols]!=1):x+=1
        width=(x-start)*step; n=(width+519)//520
        for i in range(n):
            left=start*step+i*width//n; bay=(i+1)*width//n-i*width//n
            lip=floor.resize((bay,max(19,min(bay//4,88 if v==2 else 104))),Image.Resampling.BILINEAR)
            terrain.alpha_composite(lip.transpose(Image.Transpose.FLIP_LEFT_RIGHT) if i%2 else lip,(left,y))

exts=[];subs=[];nodes=[]
def ext(p,t="Texture2D"):
    k=(t,p)
    if k not in exts:exts.append(k)
    return 'ExtResource("%s")'%(exts.index(k)+1)
def node(name,typ,parent,*props,instance=None):
    kind='instance='+instance if instance else f'type="{typ}"'
    nodes.append(f'[node name="{name}" {kind} parent="{parent}"]\n'+'\n'.join(props))
def spr(name,p,x,y,sx,sy,pa,alpha=1):
    node(name,"Sprite2D",pa,f"texture = {ext(p)}",f"position = Vector2({x}, {y})",f"scale = Vector2({sx}, {sy})",
         "centered = false",f"modulate = Color(1, 1, 1, {alpha})")
def prop(name,x,y,width,height=None,parent="Architecture",alpha=1):
    im=lua_im(name);height=height or round(width*im.height/im.width)
    spr(name+str(x),save(im,"environment/"+name),x-width/2,y-height,width/im.width,height/im.height,parent,alpha)
nodes.append('[node name="Nascente" type="Node2D"]\nscript = '+ext("res://scenes/nascente.gd","Script"))
node("Distance","Parallax2D",".","scroll_scale = Vector2(0.35, 0.50)","z_index = -30","repeat_size = Vector2(3840, 0)")
bg=cp("assets/regions/lua_nascente_distante.jpg","background.jpg")
with Image.open(art/"background.jpg") as pic:spr("Panorama",bg,0,0,3840/pic.width,2540/pic.height,"Distance")
node("Mid","Parallax2D",".","scroll_scale = Vector2(0.78, 0.86)","z_index = -21")
prop("arquitetura_arco_inteiro",2380,2050,970,1450,"Mid",.29)
node("Architecture","Node2D",".","z_index = -18")
for n,x,y,wide,tall,a in [
("terreno_calcario_aqueduto",1890,1800,1810,870,.70),("arquitetura_arco_inteiro",555,1460,970,870,.85),
("terreno_calcario_dreno",2720,2340,1030,650,.82),("arquitetura_arco_partido",3420,1664,625,630,.78)]:
    prop(n,x,y,wide,tall,alpha=a)
node("Ground","Node2D",".","z_index = -8")
for y in range(0,h,720):
    for x in range(0,w,960):
        im=terrain.crop((x,y,x+960,y+720))
        if im.getbbox():spr(f"Rock{x}_{y}",save(im,f"terrain/{x}_{y}"),x,y,1,1,"Ground")
node("TerrainCollision","StaticBody2D",".","collision_mask = 0")
for i,(x,y,width,height,v) in enumerate(boxes+[[-32,0,32,h,1],[w,0,32,h,1],[0,h,w,32,1]]):
    subs.append(f'[sub_resource type="RectangleShape2D" id="C{i}"]\nsize = Vector2({width}, {height})')
    node("C"+str(i),"CollisionShape2D","TerrainCollision",f"position = Vector2({x+width/2}, {y+height/2})",
         f'shape = SubResource("C{i}")',f"one_way_collision = {str(v==2).lower()}")
    if v==1 and width>180 and 0<y<h:
        subs.append(f'[sub_resource type="OccluderPolygon2D" id="S{i}"]\npolygon = PackedVector2Array(0,0,{width},0,{width},{height},0,{height})')
        node("S"+str(i),"LightOccluder2D","Ground",f"position = Vector2({x}, {y})",f'occluder = SubResource("S{i}")')
node("Props","Node2D",".","z_index = -3")
for p in [("recompensas_banco_apagado",624,1456,202),("mecanismos_balsa_travada",1024,1418,265),("mecanismos_guincho_fechado",3344,1664,188),("vegetacao_samambaia_00",386,1456,112),("vegetacao_grama_00",842,1456,87),("marcos_brotos_lume",1460,1248,128),("terreno_calcario_dreno",1930,944,174,61),("terreno_calcario_dreno",3130,752,146,61)]:
    prop(*p,parent="Props")
node("Markers","Node2D",".")
for i,e in enumerate(points):
    x,y=e["px"]
    node(e["__identifier"]+str(i),"Marker2D","Markers",f"position = Vector2({x}, {y})",f'metadata/iid = "{e["iid"]}"')
for n,x,y,p in [("Player",288,1456,"actors/player"),("Casco",1840,1872,"actors/casco"),("Peregrino",432,1456,"actors/peregrino"),("Interface",0,0,"ui/interface")]:
    node(n,"",".",*([] if n=="Interface" else [f"position = Vector2({x}, {y})"]),instance=ext(f"res://{p}.tscn","PackedScene"))
node("Opening","AnimationPlayer",".")
(root/"scenes/nascente.tscn").write_text("\n\n".join(["[gd_scene format=3]"]+
 [f'[ext_resource type="{t}" path="{p}" id="{i+1}"]' for i,(t,p) in enumerate(exts)]+subs+nodes).rstrip()+"\n")

for filename in ("Lora_400Regular.ttf","CormorantGaramond_400Regular.ttf","OFL-Lora.txt","OFL-Cormorant.txt"):
    cp("ui/v3/fontes/"+filename,"ui/"+filename)
for n in ("pena_cheia","pena_vazia","lume_cheio","lume_vazio","retrato","espada","investida","banco","cristal","anel"):
    cp(f"ui/v3/arte/icones/{n}.png",f"ui/{n}.png")
for n in ("logotipo","canto","crista","divisor_inferior"):
    cp(f"ui/v3/arte/ornamentos/{n}.png",f"ui/{n}.png")
for name in names:
    if name.startswith(("agua_cascata","agua_espuma","cascata_","particulas_lume")) or name in ("recompensas_pena","recompensas_banco_aceso"):
        save(lua_im(name),"environment/"+name)
print(f"Nascente {w}×{h}, {len(boxes)} shapes, {len(points)} markers")
