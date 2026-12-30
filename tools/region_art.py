"""Compile the approved A-J inventory. Images in arte/regiao are never overwritten."""
import hashlib
import io
import json
import struct
import zlib
from pathlib import Path
from PIL import Image, ImageFilter, ImageOps, ImageEnhance, ImageChops

root = Path(__file__).resolve().parents[1]
src = root / 'arte/regiao'
manifest = json.loads((src/'manifesto.json').read_text(encoding='utf8'))
plan = json.loads((src/'composicao.json').read_text(encoding='utf8'))
rows = manifest['assets']
# Placement indices refer to this revision of the manifest.
if len(rows) != 106 or hashlib.sha256('\n'.join(a['id'] for a in rows).encode()).hexdigest() != '3e79b4da3be0b09b1ac20633868b21bbdc0538307115b49da0b3738c712459b5':
    raise ValueError('Reconcile placement IDs with the updated inventory')
if [s['sala'] for s in plan['salas']] != list('ABCDEFGHIJ'):
    raise ValueError('Expected A-J composition')
target = root/'assets/region.bin'
kit=root/'arte/biomas'
layout=kit/'integracao/composicao_salas.json'
modules=json.loads((kit/'manifesto.json').read_text(encoding='utf8'))['assets']
families=['calcario','xisto','jardim','ruinas','santuario']
parts=['parede_esquerda','parede_direita','fundacao','arco']
if [a['id'] for a in modules]!=[f+'_'+k for f in families for k in parts]:
    raise ValueError('Unexpected structure order')
rooms=json.loads(layout.read_text(encoding='utf8'))['salas']
if [(r['id'],r['familia']) for r in rooms]!=list(zip('ABCDEFGHIJ',[families[i] for i in [0,3,1,1,3,0,2,3,4,4]])):
    raise ValueError('Reconcile compositions.h with biome assignments')
assets = [src/r['arquivo'] for r in rows]+[kit/r['arquivo'] for r in modules]
rows=rows+modules
pilot = root/'arte/expansao-piloto'
pilot_manifest = pilot/'manifesto.json'
pilot_rows = json.loads(pilot_manifest.read_text(encoding='utf8'))['assets']
order = ('aqueduto_triplo escarpa_descendente galeria_do_arquivo muralha_cerimonial '
         'transicao_calcario_xisto fonte_velada cristais_ancestrais campanario comporta_contrapeso '
         'aqueduto_distante abismo_distante torre_sineira_distante rosacea_distante teto_silhueta').split()
if [r['id'] for r in pilot_rows] != ['ruinas.expansao.' + name for name in order]:
    raise ValueError('Reconcile the pilot composition asset IDs')
for r in pilot_rows:
    assets.append(pilot/r['path'])
    rows.append(dict(r, largura_px=r['width'], altura_px=r['height'], tipo='recorte'))
special = root/'arte/locais-especiais'
special_manifest = special/'manifesto.json'
special_rows = json.loads(special_manifest.read_text(encoding='utf8'))['assets']
grouped = {
    'sino': 'sino_rachado viga_correntes procissao_memoria inscricao_antiga fragmento_memoria ressonancia_interrompida',
    'colosso': 'cabeca_partida mao_antebraco guincho_contrapeso reliquia_ancestral',
    'peregrinos': 'abrigo_bordado peregrino_sentado altar_velas diario_viagem amuleto_viajante lanterna_suporte',
}
order = ['ruinas.especial.'+group+'.'+name for group,names in grouped.items() for name in names.split()]
if [r['id'] for r in special_rows] != order:
    raise ValueError('Reconcile special landmark IDs with their composition')
for r in special_rows:
    assets.append(special/r['path'])
    rows.append(dict(r, largura_px=r['width'], altura_px=r['height']))
if target.exists() and target.stat().st_mtime > max(p.stat().st_mtime for p in
        assets+[special_manifest,pilot_manifest,layout,kit/'manifesto.json',src/'manifesto.json',src/'composicao.json',Path(__file__)]):
    raise SystemExit
target.parent.mkdir(exist_ok=True)
temp = target.resolve().with_suffix('.tmp')
with temp.open('wb') as out:
    out.write(b'RUI2')
    icons = [special / special_rows[i]['path'] for i in (4,9,14)]
    for i,(r,path) in enumerate(zip(rows+[special_rows[i] for i in (4,9,14)],assets+icons)):
        if hashlib.sha256(path.read_bytes()).hexdigest()!=r['sha256']:
            raise ValueError(path)
        im=Image.open(path)
        if im.size != (r.get('largura_px',r.get('width')),r.get('altura_px',r.get('height'))) or ('A' in im.getbands()) != r.get('transparente',True):
            raise ValueError(path)
        if i>=140 and (im.mode!='RGBA' or max(im.size)>768 or
                      any(not 0<=q<=1 for q in r['pivot_normalizado'])):
            raise ValueError(path)
        if i>=156:
            im=im.convert('RGBa')
            im.thumbnail((72,72),Image.Resampling.LANCZOS)
            x,y=im.width//2,im.height//2
            red,g,b,a=im.split()
            data=zlib.compress(Image.merge('RGBA',(b,g,red,a)).tobytes(),8)
        elif i>=126:
            ax,ay=(round(q*n) for q,n in zip(r['pivot_normalizado'],im.size))
            x,y=ax,ay
            red,g,b,a=im.convert('RGBa').split()
            data=zlib.compress(Image.merge('RGBA',(b,g,red,a)).tobytes(),8)
        elif r['tipo']=='fundo':
            # Overscan covers camera travel at 0.18x, even in Canal and Abismo.
            room=next(j for j,s in enumerate(manifest['salas']) if s['fundo_id']==r['id'])
            w,h=[(2090,1240),(2080,1240),(2300,1180),(2000,1510),(2240,1260),
                 (2480,1260),(2090,1240),(2300,1260),(2300,1180),(2016,1160)][room]
            im=ImageOps.fit(im.convert('RGB'),(w,h),method=Image.Resampling.LANCZOS)
            im=ImageEnhance.Color(im).enhance(.88).filter(ImageFilter.GaussianBlur(1.1))
            im=Image.blend(im,Image.new('RGB',im.size,(16,23,44)),.25 if not room else .14)
            buf=io.BytesIO()
            im.save(buf,'JPEG',quality=94,subsampling=0)
            data=buf.getvalue()
            x=y=0
        else:
            if i>=106:
                if im.mode!='RGBA': raise ValueError(path)
                ax=im.width//2
                ay=im.height if (i-106)%4==3 else r['referencia_visual_topo_px']['y_mediana']
            else:
                ax,ay=r['ancora_sugerida_px']
            if i in (21,22):
                # Feather both axes over shifted copies of the painted interiors.
                # No reflected crystals or grid of identical keystones.
                tile=im.crop((18,105 if i==21 else 24,284,230)).convert('RGB')
                tile=tile.resize((480,320),Image.Resampling.LANCZOS)
                for vertical in (False,True):
                    if vertical: tile=tile.transpose(Image.Transpose.TRANSPOSE)
                    band=62
                    w,h=tile.size
                    strip=tile.crop((0,0,band,h))
                    mask=Image.new("L",(band,1))
                    mask.putdata([round(255*(j/(band-1))**2) for j in range(band)])
                    tile.paste(strip,(w-band,0),mask.resize(strip.size))
                    tile=tile.crop((band,0,w,h))
                    if vertical: tile=tile.transpose(Image.Transpose.TRANSPOSE)
                variation=ImageChops.offset(tile.rotate(180),79,93)
                tile=Image.blend(tile,variation,.28)
                im=Image.blend(tile,Image.new('RGB',tile.size,(9,14,30)),.68).convert('RGBA')
                ax=ay=0
            ow,oh=im.size
            limit=384 if i>=106 else 540 if i in (21,22) else 340 if i in (10,27,34,40,48,54,58,68,78,80,88,89,90) else 238
            im=im.convert('RGBa')
            im.thumbnail((limit,limit),Image.Resampling.LANCZOS)
            x,y=round(ax*im.width/ow),round(ay*im.height/oh)
            red,g,b,a=im.split()
            data=zlib.compress(Image.merge('RGBA',(b,g,red,a)).tobytes(),8)
        out.write(struct.pack('<5i',*im.size,x,y,len(data)))
        out.write(data)
temp.replace(target.resolve())
print(len(rows), 'assets validated, packed bytes',target.stat().st_size)
