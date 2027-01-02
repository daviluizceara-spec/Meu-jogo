"""Merge the three supplied rooms into the current LDtk project, preserving existing layer instances."""
import copy
import json
from pathlib import Path
import sys
import re

out = Path("ldtk/Ruinas-do-Silencio.ldtk")
raw = out.read_text()
base = json.loads(raw)
candidate = json.loads(Path(sys.argv[1]).read_text())
spec = json.loads(Path("docs/prologo/prologo_layout.json").read_text())
rooms = [x["id"] for x in spec["rooms"]]
assert len(rooms) == 3 and not any(l["identifier"] in rooms for l in base["levels"])
next_uid = base["nextUid"]
prior_defs = len(base["defs"]["entities"])

def uid():
    global next_uid
    value = next_uid
    next_uid += 1
    return value

layer_defs = {x["identifier"]: x for x in base["defs"]["layers"]}
defs = {x["identifier"]: x for x in base["defs"]["entities"]}
def layers(level, name):
    return next(x for x in level["layerInstances"] if x["__identifier"] == name)
def fields(element):
    return {x["__identifier"]: x for x in element["fieldInstances"]}
def set_field(element, key, value):
    if key in fields(element):
        fields(element)[key]["__value"] = value
    else:
        definition = next(x for x in defs[element["__identifier"]]["fieldDefs"] if x["identifier"] == key)
        element["fieldInstances"].append({"__identifier": key, "__type": "String", "__value": value,
                                         "__tile": None, "defUid": definition["uid"], "realEditorValues": []})

for ed in candidate["defs"]["entities"]:
    if ed["identifier"] in ("DicaContextual", "QuebravelPrologo", "PrologoSentinela"):
        ed = copy.deepcopy(ed)
        ed["uid"] = uid()
        for f in ed["fieldDefs"]:
            f["uid"] = uid()
        base["defs"]["entities"].append(ed)
        defs[ed["identifier"]] = ed
passage = defs["Passagem"]
if not any(f["identifier"] == "PassagemId" for f in passage["fieldDefs"]):
    f = copy.deepcopy(next(f for f in passage["fieldDefs"] if f["identifier"] == "Nome"))
    f.update(uid=uid(), identifier="PassagemId", canBeNull=True, defaultOverride=None)
    passage["fieldDefs"].append(f)
room_id_field=copy.deepcopy(next(f for f in passage["fieldDefs"] if f["identifier"]=="PassagemId"))
room_id_field.update(uid=uid(),identifier="SalaId")
destinations = {"P0":"P0_Limiar","P1":"P1_Passagem","P2":"P2_Terraco","A":"ruinas.nascente"}

def update_entity(e):
    key = e["__identifier"]
    e["defUid"] = defs[key]["uid"]
    defs_here={f["identifier"]:f["uid"] for f in defs[key]["fieldDefs"]}
    for f in e["fieldInstances"]:
        f["defUid"] = defs_here[f["__identifier"]]
    if key == "Passagem":
        current = fields(e)
        set_field(e, "PassagemId", "ruinas.passagem."+str(current["Passagem"]["__value"]))
        current["Destino"]["__value"] = destinations[current["Destino"]["__value"]]

for source in candidate["levels"]:
    if source["identifier"] not in rooms:
        continue
    l = copy.deepcopy(source)
    l["uid"] = uid()
    l["fieldInstances"].append({"__identifier":"SalaId","__type":"String","__value":l["identifier"],
                                "__tile":None,"defUid":room_id_field["uid"],"realEditorValues":[]})
    for layer in l["layerInstances"]:
        layer["levelId"] = l["uid"]
        layer["layerDefUid"] = layer_defs[layer["__identifier"]]["uid"]
        for entity in layer["entityInstances"]:
            if l["identifier"]=="P2_Terraco" and entity["__identifier"]=="Segredo":
                entity["px"][0]=576
                entity["__grid"][0]=576//16
            update_entity(entity)
    base["levels"].append(l)

spring = next(l for l in base["levels"] if l["identifier"] == "A_Nascente")
source = next(l for l in candidate["levels"] if l["iid"] == spring["iid"])
assert spring["iid"] == spec["nascente"]["expected_iid"]
spring["__neighbours"].extend(n for n in source["__neighbours"] if n not in spring["__neighbours"])
old = layers(spring, "Pontos")["entityInstances"]
for entity in layers(source, "Pontos")["entityInstances"]:
    if fields(entity).get("Nome",{}).get("__value","").startswith("903 "):
        e = copy.deepcopy(entity)
        update_entity(e)
        old.append(e)
grid = layers(spring, "Collision")
x,y,w,h = spec["nascente"]["carve_left_wall"]
g = grid["__gridSize"]
for cy in range(y//g, (y+h)//g):
    for cx in range(x//g, (x+w)//g):
        grid["intGridCsv"][cy*grid["__cWid"]+cx] = 0
def encode(value, depth):
    block = json.dumps(value, ensure_ascii=False, indent="\t")
    def rows(m):
        cells = re.findall(r"\d+",m[2])
        stride = value.get("pxWid",512)//16
        content = ",\n".join(m[1]+"\t"+",".join(cells[i:i+stride]) for i in range(0,len(cells),stride))
        return '"intGridCsv": [\n'+content+"\n"+m[1]+"]"
    block = re.sub(r'"intGridCsv": \[\n((?:\t)+)\t(\s*[0-9,\s]+)\]', rows, block)
    return block.replace("\n","\n"+"\t"*depth)

def array_range(doc, name, depth):
    m=re.search(f'"{name}": +',doc)
    assert m
    start=m.end()
    return start,start+json.JSONDecoder().raw_decode(doc[start:])[1]

def append(doc,name,depth,values):
    start,end=array_range(doc,name,depth)
    last=len(doc[:end-1].rstrip())
    text=",\n".join("\t"*(depth+1)+encode(v,depth+1) for v in values)
    return doc[:last]+",\n"+text+doc[last:]

start,end=array_range(raw,"levels",1)
a_start=start+1
while raw[a_start].isspace():a_start+=1
a_end=a_start+json.JSONDecoder().raw_decode(raw[a_start:])[1]
assert json.loads(raw[a_start:a_end])["identifier"]==spring["identifier"]
raw=raw[:a_start]+encode(spring,2)+raw[a_end:]
raw=append(raw,"levels",1,base["levels"][-3:])
# Replace the existing Passagem definition in place, then append the new definitions.
start,end=array_range(raw,"entities",2)
m=re.search(r'\{\s*"identifier": "Passagem"',raw[start:end])
assert m
a_start=start+m.start()
a_end=a_start+json.JSONDecoder().raw_decode(raw[a_start:])[1]
raw=raw[:a_start]+encode(passage,3)+raw[a_end:]
raw=append(raw,"entities",2,base["defs"]["entities"][prior_defs:])
raw=append(raw,"levelFields",2,[room_id_field])
raw=re.sub(r'("nextUid": )\d+',lambda m:m[1]+str(next_uid),raw,count=1)
assert json.loads(raw)["levels"]==base["levels"]
out.write_text(raw)
