"""Display-space art for A_Nascente. Coordinates in placements are LDtk world units."""
import hashlib
import json
import struct
from pathlib import Path

from PIL import Image, ImageChops, ImageOps, ImageFilter

ROOT = Path(__file__).resolve().parents[1] / "arte/nascente_v2"
MANIFEST = ROOT / "manifesto.json"
SCALE = 2/3


def sources():
    assets = json.loads(MANIFEST.read_text(encoding="utf8"))["assets"]
    result = {}
    for row in assets:
        if row["categoria"] == "referencias":
            continue
        path = ROOT / row["arquivo"]
        key = row["id"]
        if path.stem != key or key in result or hashlib.sha256(path.read_bytes()).hexdigest() != row["sha256"]:
            raise ValueError(path)
        im = Image.open(path)
        if im.size != (row["largura_px"], row["altura_px"]) or row["transparente"] != ("A" in im.getbands()):
            raise ValueError(f"Dimensions/alpha: {key}")
        result[key] = im.convert("RGBA")
    if len(result) != 104:
        raise ValueError("Incomplete V2")
    return result


def px(n):
    return round(n * SCALE)


def tone(im, color, amount):
    result = Image.blend(im, Image.new("RGBA", im.size, color), amount)
    result.putalpha(im.getchannel("A"))
    return result


def resized(im, w, h):
    return im.convert("RGBa").resize((w, h), Image.Resampling.LANCZOS).convert("RGBA")


def write(out, key, layer, im, x=0, y=0):
    if len(key.encode()) > 31:
        raise ValueError(key)
    out.write(struct.pack("<32s6i", key.encode(), *im.size, x, y, layer, 1))
    r,g,b,a = im.convert("RGBa").split()
    out.write(Image.merge("RGBA", (b,g,r,a)).tobytes())


# Left/right endpoints come from exposed collision runs. The last value
# marks the walking plane in the unscaled cutout (below petals and grasses).
DECKS = {
    480: [("bloco_07", 5), ("bloco_04", 5)],
    576: [("piso_pequeno", 5)],
    672: [("bloco_08", 5), ("bloco_06", 6), ("bloco_03", 7), ("bloco_01", 7)],
    1248: [("piso_medio_flores", 37)],
    1344: [("piso_longo_flores", 36)],
    1408: [("bloco_08", 5), ("bloco_04", 5)],
    1456: [("bloco_03", 7), ("bloco_01", 7), ("bloco_08", 5), ("bloco_05", 5)],
    1504: [("piso_pendente", 12)],
    1664: [("bloco_02", 6), ("bloco_07", 5), ("bloco_06", 6), ("bloco_09", 5)],
    1872: [("piso_vermelho", 10)],
    1920: [("piso_pedra", 5), ("bloco_04", 5)],
    2064: [("plataforma_madeira", 15)],
    2144: [("bloco_03", 7)],
    2288: [("piso_curto", 9)],
    2352: [("bloco_09", 5), ("bloco_05", 5)],
    2512: [("piso_musgo", 15)],
    2560: [("bloco_08", 6)],
    2784: [("bloco_06", 7), ("plataforma_corrente", 8), ("bloco_01", 7)]
}


def surfaces(layer):
    grid = layer["intGridCsv"]
    w = layer["__cWid"]
    count = 0
    for y, pieces in DECKS.items():
        i = y//16*w
        row = [v if v == 2 or grid[i+x-w] != 1 else 0 for x,v in enumerate(grid[i:i+w])]
        runs = []
        x = 0
        while x < w:
            start, value = x, row[x]
            while x < w and row[x] == value:
                x += 1
            if value:
                runs.append((16*start,16*x,value))
        if len(runs) == 1:
            a,b,v = runs[0]
            edges = [round(a+(b-a)*j/len(pieces)) for j in range(len(pieces)+1)]
            runs = [(l,r,v) for l,r in zip(edges,edges[1:])]
        if len(runs) != len(pieces):
            raise ValueError((y,runs,pieces))
        for (a,b,v),(key,contact) in zip(runs,pieces):
            count += v == 2
            yield a,b,y,key,contact
    if count != 9:
        raise ValueError("Platform count")


def bake(out, layer):
    art = sources()
    records = []
    used = {"panorama_ruinas", "ruinas_distantes"}

    def add(key, plane, im, x=0, y=0):
        records.append((key, plane, im, x, y))

    # A small, softly focused distant vista. Extend the sky into the vaulted
    # ceiling so the halo stays below the soffit at the initial camera position.
    vista = resized(art["panorama_ruinas"], 1990, 1058).crop((135,0,1990,1058))
    # Continue the unoccupied margin with the edge cliffs, keeping the halo unique.
    right = ImageOps.mirror(vista.crop((1620,0,1855,1058)))
    sky = Image.new("RGBA", (2090, 1310))
    sky.paste(vista, (0,252))
    sky.paste(right, (1855,252))
    cap = ImageOps.flip(sky.crop((0,252,2090,504))).filter(ImageFilter.GaussianBlur(28))
    fade = Image.new("L", (1,252))
    fade.putdata([int(255*(1-y/251)**1.3) for y in range(252)])
    sky.paste(cap, (0,0))
    sky.paste("#0b1121", (0,0,2090,252), fade.resize(cap.size))
    # Feather the extension through the dark upper cliff, avoiding a horizontal seam.
    blend = Image.new("L", (1,135))
    blend.putdata([round(255*(1-k/134)**2) for k in range(135)])
    sky.paste(ImageOps.flip(cap.crop((0,117,2090,252))), (0,252), blend.resize((2090,135)))
    sky = tone(sky.filter(ImageFilter.GaussianBlur(1.4)), "#34557b", .17)
    add("panorama_ruinas", 0, sky)
    # The second opaque panorama has a dark sky. Fade its borders into the mist.
    distant = resized(art["ruinas_distantes"], 2020, 318)
    alpha = Image.new("L", (1,318))
    alpha.putdata([int(138*min(1,y/116,(317-y)/105)) for y in range(318)])
    distant.putalpha(alpha.resize(distant.size))
    add("ruinas_distantes", 10, tone(distant, "#385778", .32))

    # Source the submerged masonry from the shaded interiors of the blocks.
    for i in range(6):
        tile = art[f"bloco_0{i+1}"]
        tile = tile.crop((10, 24, tile.width-10, tile.height-7))
        tile = resized(tile, 276, 210)
        tile.putalpha(255)
        add(f"fundo_{i}", 30, tone(tile, "#10182c", .23))

    def feather(im, start=.5, end=1.0, reverse=False):
        a = Image.new("L",(1,im.height))
        a.putdata([round(255*max(0,min(1,(end-y/(im.height-1))/(end-start)))) for y in range(im.height)])
        mask = a.resize(im.size)
        if reverse:
            mask = ImageOps.flip(mask)
        im.putalpha(ImageChops.multiply(im.getchannel("A"), mask))

    def place(key, x, y, w, plane=35, *, top=False, flip=False, tint=0, h=None):
        used.add(key)
        im = art[key]
        if key == "estatua_rosto":
            # Isolated pixels from the neighbouring object on the concept sheet.
            im = im.copy()
            im.paste((0,0,0,0), (0,0,12,70))
        width = px(w)
        height = px(h) if h else round(width * im.height/im.width)
        im = resized(im, width, height)
        if flip:
            im = ImageOps.mirror(im)
        if tint:
            im = tone(im, "#152442" if plane >= 30 else "#42678a", tint)
        if key.startswith(("lampiao_", "braseiro", "velas")):
            r,g,b,a = im.split()
            warm = ImageChops.subtract(r,b)
            bloom = warm.filter(ImageFilter.GaussianBlur(max(3,width//8)))
            glow = Image.new("RGBA",im.size,(255,131,42))
            glow.putalpha(bloom.point(lambda v:min(172,v*2)))
            im = Image.alpha_composite(im,glow)
        if key.startswith("cachoeira"):
            feather(im,.72)
            feather(im,.85,reverse=True)
        if key == "nevoa":
            im.putalpha(im.getchannel("A").point(lambda v: round(.42*v)))
        if key in ("rocha_alta","rocha_01","rocha_grupo_03","rocha_musgo_01") and tint == .48:
            feather(im,.52)
        if plane == 34:
            feather(im,.39)
            im = tone(im, "#293f59", .32)
        if plane == 70 or key == "borda_rocha_esq" or key.startswith("rampa_") or (plane == 41 and key in ("rocha_grupo_03","estatua_rosto")):
            feather(im,.67)
        if plane == 35 and top and key.startswith(("piso_", "borda_", "musgo_pendente_rocha")):
            feather(im,.55,reverse=True)
        left, upper, right, lower = im.getbbox()
        add(key, plane, im.crop((left, upper, right, lower)),
            px(x)-width//2+left, px(y)-(0 if top else height)+upper)

    # Ruins in the middle distance. Only their lower ends pass under the decks.
    place("ruina_arco", 1070, 1540, 840, 18, tint=.32)
    place("cachoeira_fina_02", 1135, 1440, 148, 19, tint=.14)
    place("arco_estandartes", 3510, 1745, 720, 18, tint=.23)
    place("estatua_rosto", 2970, 2270, 452, 18, tint=.4)
    place("estatua_sacerdote", 3400, 790, 515, 18, tint=.46)
    place("ruina_arco", 2590, 2830, 730, 18, tint=.45, flip=True)
    place("cachoeira_larga", 1920, 2780, 424, 19, h=1540, tint=.32)
    place("cachoeira_fina_01", 1560, 2600, 172, 19, h=1515, tint=.28)
    place("nevoa", 2370, 2100, 674, 19)
    place("nevoa", 1710, 2770, 699, 19, flip=True)

    # The jagged undersides of the mossy cutouts soften the ceiling steps.
    for j,(x,y,w) in enumerate([(128,736,370),(455,528,376),(721,416,262),(893,288,388),
                                 (1230,240,392),(1515,144,346),(1890,144,484),(2180,208,414),
                                 (2600,736,289),(3290,736,325),(3620,736,409),(3000,1808,354)]):
        place(["borda_pendente_02","piso_pendente","musgo_pendente_rocha","piso_curto"][j%4],
              x,y-97,w,35,top=True,h=[355,242,199,223][j%4],tint=.57,flip=j%3==0)
    for x,y,w,k in [(358,524,196,1),(609,482,108,3),(131,712,197,2),(891,272,247,3),
                    (2090,190,127,1),(2440,723,217,2),(2860,710,199,1),(3575,700,260,3),
                    (3070,1787,167,2),(1120,204,108,2)]:
        place(f"musgo_pendente_0{k}",x,y,w,35,top=True,tint=.37)
    for x,y,w,k,h in [(2403,736,195,3,314),(2690,736,420,1,220),(3100,736,348,2,223),
                      (3499,736,378,1,282),(3637,736,211,3,216),(2896,1808,231,1,248),
                      (3246,1808,576,3,210),(363,528,191,2,290),(2310,208,202,1,319)]:
        place(f"borda_pendente_0{k}",x,y-96,w,top=True,h=h,tint=.6,flip=k==2)
    place("tecido_suspenso", 2990, 103, 305, top=True, tint=.28)
    place("bandeira_01", 239, 716, 151, top=True)
    place("bandeira_04", 3681, 805, 116, top=True)
    place("lampiao_03", 417, 518, 149, top=True)
    place("uniao_arco_musgo", 203, 144, 595,top=True,tint=.35)
    place("coluna_02", 138, 1472, 339, tint=.15)
    place("bandeira_03", 112, 1067, 102, top=True)
    place("coluna_01", 2858, 1704, 242,tint=.2)
    place("bandeira_02", 2775, 707, 170, top=True)
    place("lampiao_03", 3292, 698, 103, top=True)
    place("tecido_suspenso", 3148, 692, 251, top=True,tint=.18)
    place("musgo_pendente_rubro", 2394, 473, 135, 41, top=True)
    place("musgo_pendente_01", 3358, 99, 331, top=True,tint=.46)
    place("musgo_pendente_02", 3614, 85, 233, top=True,tint=.41)
    place("borda_pendente_03", 2672, 19, 258, top=True,h=245,tint=.58)
    place("musgo_pendente_03", 2923, 101, 188, top=True,tint=.45)
    place("borda_pendente_01", 3712, 42, 250, top=True,h=281,tint=.42)
    place("bandeira_04", 2403, 116, 107, top=True,tint=.3)
    place("lampiao_03", 3189, 108, 81, top=True)
    place("rocha_musgo_01", 3559, 1956, 249, 41, tint=.24)
    place("estatua_rosto", 1157, 2672, 608, 41, tint=.43)
    place("rocha_grupo_03", 1127, 2820, 633, 41, tint=.46)
    place("musgo_pendente_02", 917, 1406, 134, 41, top=True)
    place("musgo_pendente_01", 1342, 1265, 187, 41, top=True)


    place("musgo_pendente_02", 3202, 1661, 161, 41, top=True)
    place("borda_pendente_03", 3423, 1693, 159, 41, top=True, h=178,tint=.4)
    place("lampiao_02", 1410, 1261, 162)
    place("lampiao_01", 3025, 1648, 187)
    place("velas", 795, 1458, 60)
    place("braseiro", 2460, 2580, 108)
    place("obelisco_luz", 3618, 683, 114)
    place("cachoeira_rocha", 2268, 2110, 185, 19, h=740,top=True)
    place("queda_baixa", 2243, 2795, 210, 36)
    place("respingo_01", 2022, 2784, 144, 36)
    place("respingo_03", 1963, 2787, 94, 36)
    place("respingo_02", 2170, 2786, 111, 36)

    # Recessed ribs beneath the spillway, ledges and lower timber gallery.
    for key,x,y,w,h in [
        ("arco_meio_esq",1859,1354,208,361),("arco_meio_dir",2074,1354,217,398),
        ("uniao_arco_dir",2610,1532,258,310),("coluna_01",2670,1560,112,490),
        ("uniao_arco_esq",1710,1882,299,234),("uniao_arco_dir",2712,1937,245,292),
        ("coluna_02",1810,2081,84,255),("coluna_01",2019,2081,75,220),
        ("arco_meio_esq",1773,2301,173,281),("arco_curto",2114,2534,312,266),
        ("uniao_arco_dir",2732,579,112,136)]:
        place(key,x,y,w,34,top=True,h=h,tint=.36)

    place("rocha_01",2344,723,111,35,h=222,tint=.48)
    place("musgo_pendente_03",2347,493,103,41,top=True,tint=.27)
    place("rocha_grupo_03",2974,2314,164,35,h=197,tint=.48)
    # Stagger the outer silhouettes of the two banks and keep the tops recessed.
    for i,(x,y,w,h) in enumerate([
        (1510,1528,207,239),(1489,1750,272,334),(1530,1945,168,291),
        (1481,2171,281,307),(1520,2452,188,295),(1474,2705,302,337),
        (1501,2832,256,229),(2901,1911,242,231),(3011,2164,229,215),
        (2778,2530,241,161),(2406,2790,197,213)]):
        key = ("rocha_alta","rocha_grupo_03","rocha_01","rocha_musgo_01")[i%4]
        place(key,x,y,w,35,h=h,flip=i%3==1,tint=.48)
    place("cachoeira_fina_01",1566,2714,95,36,h=1440,tint=.34)
    place("nevoa",1755,1845,488,36,flip=True)
    place("nevoa",2510,2330,476,36)
    for x,y,w,key in [(1491,1510,98,"musgo_pendente_02"),(1467,1894,124,"musgo_pendente_01"),
                      (1841,1350,82,"flores_03"),(2570,1512,69,"grama_01"),
                      (1900,2298,86,"folhas_verdes_02"),(1789,2301,61,"flores_04"),
                      (2241,2522,83,"grama_02"),(2785,1932,103,"folhas_rubras_03"),
                      (1701,1880,62,"grama_03"),(2838,2372,89,"flores_01")]:
        place(key,x,y,w,41,tint=.17)
    for x,y in [(629,1372),(1831,1660),(2567,1869),(1619,2614),(2922,630)]:
        place("particulas_luz",x,y,111,44)

    # Broken capitals inside the vault, never on a traversable surface.
    for key,x,y,w in [
        ("arco_meio_esq",2423,290,157),("arco_meio_dir",3678,309,156),
        ("quina_01",2301,393,110),("quina_02",3761,380,103),
        ("uniao_arco_esq",71,1044,177),("uniao_arco_dir",3754,1122,194),
        ("arco_curto",3274,1834,185),("canto_pedra",3510,2034,151)]:
        place(key,x,y,w,35,tint=.46)
    # Split joints sit behind the stone or wooden walkable edges.
    for key,x,y,w in [
        ("uniao_01",1110,1447,122),("uniao_02",2963,1714,124),
        ("uniao_03",3245,1737,142),("canto_musgo",1490,1368,184),
        ("canto_folhas",2913,1791,201),("borda_rocha_esq",602,1566,209)]:
        place(key,x,y,w,35,tint=.21)
    # Broken scree in the shadows at the base of the carved head.
    for key,x,y,w in [("rampa_sobe_longa",720,2830,515),("rampa_desce_longa",1204,2850,478),
                      ("rampa_sobe_curta",1420,2870,337)]:
        place(key,x,y,w,35,tint=.68)
    for key,x,y,w in [("fragmento_01",403,1461,43),("fragmento_02",3130,1670,27),
                      ("fragmento_03",1495,2794,82)]:
        place(key,x,y,w,41,tint=.15)

    # Narrow silhouettes and low clusters deliberately leave the spawn, seat,
    # ferry, winch and both exits readable.
    for name,x,y,w in [
        ("rocha_grupo_03",89,1487,272),("folhas_rubras_03",165,1468,182),
        ("planta_azul_01",31,1468,191),("flores_01",450,1463,117),
        ("grama_02",360,1466,70),("folhas_verdes_01",746,1461,110),
        ("grama_03",810,1460,85),("folhas_rubras_01",1188,1421,112),
        ("rocha_04",1236,1427,133),("flores_03",1273,1262,73),
        ("planta_azul_03",1565,1268,86),("grama_01",2101,1353,84),
        ("folhas_rubras_02",2416,1518,126),("grama_02",2380,1517,83),
        ("rocha_grupo_02",2930,1687,301),("flores_04",3106,1676,63),
        ("rocha_musgo_01",3596,1684,199),("folhas_rubras_01",3681,1678,113),
        ("planta_azul_02",1646,1883,115),("rocha_02",3390,1954,254),
        ("folhas_verdes_02",3258,1931,124),("pedras_pequenas",2633,1932,77),
        ("rocha_grupo_01",3092,2171,232),("planta_azul_01",3006,2159,142),
        ("rocha_alta",2864,2376,238),("rocha_01",2719,2373,147),
        ("planta_azul_03",2622,2365,147),("flores_02",2167,2521,81),
        ("rocha_03",2372,2802,198),("folhas_rubras_02",1664,2793,95),
        ("grama_01",2418,494,93),("flores_04",2713,489,69),
        ("folhas_rubras_03",3250,690,191),("rocha_grupo_02",3658,696,182)]:
        place(name,x,y,w)

    for a,b,y,key,contact in surfaces(layer):
        used.add(key)
        im = art[key]
        w = px(b)-px(a)
        # Trim the two transparent guard pixels, overlap irregular corners slightly.
        overlap = {"bloco_03": 22, "bloco_04": 16, "piso_longo_flores": 18,
                   "piso_pendente": 17, "piso_vermelho": 18, "piso_pedra": 15,
                   "piso_curto": 24, "piso_musgo": 20}.get(key, 8)
        scale = (w+overlap)/(im.width-4)
        height = round(im.height*min(scale,1.55))
        inset = {"bloco_03": 2, "piso_musgo": 3, "piso_curto": 3,
                 "piso_vermelho": 2, "piso_pendente": 1}.get(key, 0)
        top = px(y)-round(contact*height/im.height)-inset
        im = resized(im,round(im.width*scale),height)
        if key.startswith("bloco"):
            feather(im,.2,.88)
        add(key, 40, im, px(a)-(im.width-w)//2, top)
    for x,y,w,key in [(744,1456,140,"musgo_pendente_01"),(105,1456,150,"musgo_pendente_rubro"),
                      (1550,1249,91,"musgo_pendente_03"),(2866,1663,118,"musgo_pendente_02"),
                      (3507,1666,162,"musgo_pendente_rubro"),(2621,2355,94,"musgo_pendente_01")]:
        place(key,x,y-9,w,41,top=True)
    for key,x,y,w in [("musgo_pendente_02",1510,1421,143),
                      ("folhas_rubras_01",1500,2049,150),("planta_azul_02",1504,2260,168),
                      ("rocha_grupo_01",1505,2274,194),("musgo_pendente_03",1512,2319,139),
                      ("planta_azul_03",1634,2792,145),("rocha_01",1510,2813,207),
                      ("rocha_02",2238,2821,206),("pedras_pequenas",2275,2794,100),
                      ("folhas_rubras_03",3680,681,126),("grama_02",2582,1937,73),
                      ("rocha_04",2925,1687,143),("rocha_03",49,1483,201)]:
        place(key,x,y,w,41,tint=.22)
    for x,y,w,key in [(411,1279,70,"petalas_brancas"),(1288,1128,83,"particulas_luz"),
                      (2335,1346,78,"petalas_rubras"),(3110,1537,70,"particulas_luz"),
                      (2110,2490,81,"particulas_luz"),(2671,455,74,"petalas_brancas")]:
        place(key,x,y,w,44)

    # Dark side silhouettes move slightly faster than the character plane.
    for key,x,y,w in [("rocha_grupo_01",28,1740,488),("planta_azul_02",1,1598,389),
                      ("folhas_rubras_01",34,1570,206),("rocha_grupo_03",3820,2020,622),
                      ("planta_azul_01",3860,1810,406),("planta_azul_03",1470,2800,392)]:
        place(key,x,y,w,70,tint=.82)
    if art.keys() - used:
        raise ValueError(f"Unassigned PNGs: {art.keys() - used}")
    for record in sorted(records, key=lambda rec: rec[1]):
        write(out, *record)
    return len(records)
