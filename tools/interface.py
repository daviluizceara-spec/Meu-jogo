"""Build the screen-space artwork and TRF1 bundle. Never import mockups."""
import hashlib, io, json, struct
from pathlib import Path
from PIL import Image
base = Path(__file__).resolve().parents[1]
src = base/'ui'
meta = json.loads((src/'manifesto.json').read_text('utf8'))
target = base/'assets/interface.bin'
sources = [src/i['arquivo'] for i in meta['arte']+meta['fontes']]
if target.exists() and target.stat().st_mtime > max(p.stat().st_mtime for p in
        sources+[Path(__file__),src/'manifesto.json',src/'integracao/layout.json']):
    raise SystemExit
assert [i['id'] for i in meta['arte']]==('pena lume broche seletor selo_guardiao mapa diario opcoes '
    'divisor canto terminal_boss foco_menu emblema divisor_boss menu_principal').split()
assert [i['id'] for i in meta['fontes']]=='titulo cabecalho menu dialogo pequeno rotulo'.split()
for r,p in zip(meta['arte']+meta['fontes'],sources):
    if hashlib.sha256(p.read_bytes()).hexdigest()!=r['sha256']:
        raise ValueError(p)
sizes=[(32,64),(19,34),(68,76),(36,26),(80,82),(64,48),(43,51),(24,52),
       (486,48),(54,54),(115,36),(490,72),(64,80),(152,36)]
tmp=target.resolve().with_suffix('.tmp')
with tmp.open('wb') as out:
    out.write(b'TUI1')
    for i,r in enumerate(meta['arte']):
        im=Image.open(sources[i])
        assert im.size==(r['largura_px'],r['altura_px'])
        if i==14:
            jpeg=io.BytesIO()
            im.convert('RGB').resize((1920,1080),Image.Resampling.LANCZOS).save(jpeg,'JPEG',quality=97,subsampling=0)
            out.write(struct.pack('<I',jpeg.tell())+jpeg.getvalue())
        else:
            assert im.mode=='RGBA'
            red,g,b,a=im.convert('RGBa').resize(sizes[i],Image.Resampling.LANCZOS).split()
            out.write(struct.pack('<II',*sizes[i]))
            out.write(Image.merge('RGBA',(b,g,red,a)).tobytes())
    for p in sources[15:]:
        out.write(p.read_bytes())
tmp.replace(target.resolve())
print('15 PNG, 6 TRF1 OK',target.stat().st_size)
