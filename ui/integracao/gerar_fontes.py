"""Gerador offline de glifos antialias TRF1 (Pillow/FreeType só no host).
O runtime C++ lê apenas o arquivo pré-rasterizado. Posicionamento relativo à baseline."""
from pathlib import Path
from PIL import ImageFont
import struct,json,hashlib
root=Path(__file__).resolve().parent.parent
fonts=root/'fontes'
# Portuguese Latin-1 plus punctuation and a replacement glyph.
points=list(range(32,127))+list(range(160,256))+[0x2010,0x2011,0x2013,0x2014,0x2018,0x2019,0x201c,0x201d,0x2022,0x2026,0x2039,0x203a,0x20ac,0xfffd]
faces=[('titulo','CormorantGaramond_700Bold.ttf',110),('cabecalho','CormorantGaramond_700Bold.ttf',66),('menu','Lora_400Regular.ttf',40),('dialogo','Lora_400Regular.ttf',34),('pequeno','Lora_400Regular.ttf',26),('rotulo','Lora_700Bold.ttf',28)]
out=[]
for ident,filename,px in faces:
 font=ImageFont.truetype(str(fonts/filename),px)
 ascent,descent=font.getmetrics(); records=[]; payload=bytearray()
 for cp in sorted(set(points)):
  c=chr(cp)
  if cp==0xfffd:c='?'
  mask,offset=font.getmask2(c,mode='L',anchor='ls')
  w,h=mask.size; l,t=offset; adv=round(font.getlength(c)*64)
  b=bytes(mask)
  assert len(b)==w*h
  records.append(struct.pack('<IHHhhiI',cp,w,h,l,t,adv,len(payload)))
  payload.extend(b)
 f=fonts/(ident+'.trf')
 f.write_bytes(struct.pack('<4sIiiI',b'TRF1',len(records),ascent,descent,len(payload))+b''.join(records)+payload)
 out.append({'id':ident,'arquivo':str(f.relative_to(root)),'font_file':filename,'size_1080p_px':px,'glyphs':len(records),'ascent':ascent,'descent':descent,'sha256':hashlib.sha256(f.read_bytes()).hexdigest(),'bytes':f.stat().st_size})
(fonts/'manifesto_fontes.json').write_text(json.dumps(out,ensure_ascii=False,indent=2))
print([(x['id'],x['glyphs'],x['bytes']) for x in out])
