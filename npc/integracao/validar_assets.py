"""Check manifest asset files and byte hashes. No external dependency."""
from pathlib import Path
import json, hashlib, struct,zlib
root=Path(__file__).resolve().parent.parent
m=json.loads((root/'manifesto.json').read_text())
narr=json.loads((root/'narrativa/dialogos_pt_BR.json').read_text())
seen=set(); count=0
def png(meta):
 global count
 f=root/meta['arquivo']
 assert f.is_file() and f not in seen
 seen.add(f)
 b=f.read_bytes()
 assert hashlib.sha256(b).hexdigest()==meta['sha256'], f
 assert b[:8]==b'\x89PNG\r\n\x1a\n'
 w,h,depth,ctype,_,_,_=struct.unpack('>IIBBBBB',b[16:29])
 assert (w,h)==(meta['largura_px'],meta['altura_px'])
 assert depth==8 and ctype==6,(f,depth,ctype)
 # Check CRC for all PNG chunks.
 offset=8
 while offset<len(b):
  size=struct.unpack('>I',b[offset:offset+4])[0]
  typ=b[offset+4:offset+8]; payload=b[offset+8:offset+8+size]
  assert zlib.crc32(typ+payload)&0xffffffff==struct.unpack('>I',b[offset+8+size:offset+12+size])[0]
  offset+=size+12
 assert offset==len(b)
 count+=1
nids={n['id'] for n in narr['npcs']}
assert len(nids)==4 and {n['id'] for n in m['npcs']}==nids
for n in m['npcs']:
 png(n['atlas']);assert (n['atlas']['largura_px'],n['atlas']['altura_px'])==(1344,896)
 assert n['anchor_px']==[224,430]
 for i,f in enumerate(n['frames']):
  png(f); assert f['index']==i and f['rect_px']==[i%3*448,i//3*448,448,448]
  assert (f['largura_px'],f['altura_px'])==(448,448)
 assert set(n['retratos'])=={'neutral','attentive','solemn'}
 for f in n['retratos'].values():png(f)
 for animation in n['animacoes'].values():
  assert all(0<=f['index']<6 and f['ms']>0 for f in animation['frames'])
for i in m['itens']:png(i)
assert {i['id'] for i in m['itens']} >= {n['quest']['reward']['id'] for n in narr['npcs']}
assert set(m['mapa_objetivos'])=={obj['event_flag'] for n in narr['npcs'] for obj in n['quest']['objectives']}
assert set(m['mapa_objetivos'].values())<={i['id'] for i in m['itens']}
assert count==48
print(f'OK: {count} PNGs — hashes, dimensões, RGBA8, CRCs, atlas, retratos e itens.')
