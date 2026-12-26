"""Original ink plates for the Ruins. Coordinates in the foreground use the physics grid.
Run through build-rig.sh. Intermediates in build/plates are editable SVGs.
"""
import ctypes as c, math, random, struct, subprocess
from pathlib import Path
from math import cos, sin, pi
out=Path('build/plates')
out.mkdir(exist_ok=True,parents=True)
rooms=[[] for _ in range(9)]
for line in subprocess.check_output(['build/layout'],text=True).splitlines():
    i,name,*v=line.split()
    rooms[int(i)].append((name,*map(int,v)))
# sky, mist, distant stone, ink, lit edge, flower, sun
palettes=[
'10213a 87d6c0 396d78 101626 426069 ffb282 fff9bf',
'221935 e9ad83 835469 21162b 66505b f1ab59 ffe6a3',
'162743 a9b8de 525988 15152d 494967 9fd8ff fff9df',
'151529 d07b69 804253 1e1326 654051 ff8e61 ffd7a1',
'241638 b5a0d4 64487e 1e172e 544062 ffa666 fff5cf',
'081931 59bcce 226486 09172c 315478 80ffff d4fff8',
'2f1a36 f4adb2 905079 201427 6f3952 ff7a99 fff0cb',
'1a1e37 81b4ad 46586d 13152b 45425c e8bf72 ffeec0',
'1e162c cf9b76 764255 180f24 584258 f69c54 ffe2a2']
def start(w,h,view=''):
    global svg
    svg=[f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" {view} stroke-linejoin="round" stroke-linecap="round">','<defs>']
    def grad(name,colors,rad=False,opacity=None):
        tag='radialGradient' if rad else 'linearGradient'
        coords='' if rad else ' x1="0" x2="0" y2="1"'
        svg.append(f'<{tag} id="{name}"{coords}>')
        for j,col in enumerate(colors):
            a=1 if not opacity else opacity[j]
            svg.append(f'<stop offset="{j/(len(colors)-1)}" stop-color="#{col}" stop-opacity="{a}"/>')
        svg.append(f'</{tag}>')
    grad('sky',[sky,far,mist,far])
    grad('stone',[edge,ink,'090b18']);grad('tower',[far,ink]);grad('rim',[mist,edge,ink])
    grad('metal',['ffedb5','dc9b5c','965641','452539'])
    grad('night',[ink,'080914']);grad('drape',[ink,'722638','a74538','4a1931'])
    grad('mist',[mist,mist],False,[0,.75])
    grad('light',[sun,sun],False,[.32,0])
    for k,tone in (('glow',sun),('haze',mist),('flame',petal),('shade',ink)):
        grad(k,[tone]*4,True,[1,.54,.19,0])
    svg.append('</defs>')
def col(v):
    if v=='none':return v
    return 'url(#'+v[1:]+')' if v.startswith('@') else '#'+v
def path(d,f='none',s='none',w=1,a=1):
    svg.append(f'<path fill="{col(f)}" d="{d}" stroke="{col(s)}" stroke-width="{w}" opacity="{a}"/>')
def oval(x,y,rx,ry,f,a=1,s='none',w=1):
    svg.append(f'<ellipse cx="{x}" cy="{y}" rx="{rx}" ry="{ry}" fill="{col(f)}" opacity="{a}" stroke="{col(s)}" stroke-width="{w}"/>')
def group(x=0,y=0,z=1,rot=0,flip=1,alpha=1):
    svg.append(f'<g transform="translate({x} {y}) rotate({rot}) scale({z*flip} {z})" opacity="{alpha}">')
def end():svg.append('</g>')
def leaf(x,y,z,rot,tone):
    group(x,y,z,rot)
    path('M0 0 Q-21 -17 -7 -45 Q-4 -58 -7 -66 Q23 -32 0 0',tone)
    end()
def frond(x,y,z,rot,tone):
    group(x,y,z,rot)
    path('M0 0 Q-7 -83 42 -168 Q0 -89 0 0',tone,tone,2)
    for j in range(1,9):
        t=j/10
        for s in [-1,1]:
            leaf(int(42*t*t-9*t),-170*t,(1-t*.79)*U(.66,1.25),18+s*(54-t*23),tone)
    end()
def grass(x,y,z,color,bloom=False):
    group(x,y,z)
    for j in range(10):
        h=R(17,76); dx=R(-48,48)
        path(f'M0 0 Q{dx//2} {-h//2} {dx} {-h} Q{dx//3} {-h//3} {R(-12,12)} 0',color)
    if bloom:
        for j in range(4):
            u,v=R(-29,29),R(-94,-52)
            path(f'M0 0 Q{u} -32 {u} {v}','none',color,2)
            for deg in [-46,0,42]:leaf(u,v,.27,deg,petal)
            oval(u,v-3,3,5,sun)
    end()
def vine(x,y,z,flip=1,tone=None):
    group(x,y,z,flip=flip)
    color=tone or ink
    path('M0 -56 Q37 62 6 120 T14 310 Q3 254 2 231 Q-29 179 0 120 Q25 55 -13 -56',color)
    for j in range(11):
        y=R(12,232);x=int(17*sin(y/41))
        leaf(x,y,U(.32,.92),R(105,173)*(-1 if j%2 else 1),color)
    end()
def branch(x,y,z,flip,tone):
    group(x,y,z,flip=flip)
    path('M-12 210 Q80 40 64 -120 L26 -247 L90 -158 Q160 -283 164 -343 Q157 -198 130 -163 Q257 -232 300 -302 L275 -237 Q399 -241 497 -320 Q480 -293 432 -253 Q586 -260 640 -365 Q594 -221 403 -221 L273 -192 Q106 -131 126 -13 Q174 107 48 210Z',tone)
    path('M86 -72 Q159 -191 319 -202 Q198 -196 172 -126 L258 -145 Q137 -107 122 -21',edge,'none',1,.46)
    path('M370 -225 Q450 -214 568 -154 Q468 -185 357 -208 M186 -218 Q212 -280 183 -387 Q224 -335 220 -256',tone)
    for j in range(28):
        u=R(180,609);v=-190-int((u-290)*.23)+R(-50,28)
        leaf(u,v,U(.5,1.2),R(-85,112),tone)
    end()
def chain(x,y,length,z,tone):
    group(x,y,z)
    for j in range(0,int(length/z),34):
        oval(0,j,8,23,'none',1,tone,4)
        path(f'M0 {j+8}v19','none',tone,5)
    end()
def pennant(x,y,z):
    group(x,y,z)
    path('M0 0 L134 1 Q124 262 157 463 L119 415 L114 454 L89 417 L75 543 L22 429 L20 461 L-29 490 Q12 312 0 0','@drape',ink,4)
    path('M10 7 Q24 339 -5 453 L64 365 L133 425 Q112 290 122 5 M0 288 L67 362 L139 277 M55 220 L67 109 L81 220 L66 287Z','none','d99458',2,.8)
    path('M46 0 Q20 253 68 519 L50 320 L95 0',ink,'none',1,.29)
    end()
def bell(x,y,z,rot):
    group(x,y,z,rot)
    oval(0,-24,39,55,'none',1,ink,22)
    oval(8,323,41,146,'@metal',1,ink,9)
    path('M-259 345 Q-156 254 -154 116 C-143 -60 145 -64 152 106 Q157 256 244 322 L261 363 Q11 453 -262 357Z','@tower',ink,9)
    path('M-243 348 Q-2 288 252 348 Q7 440 -243 348',ink)
    path('M-158 91 Q-13 40 153 91 M-182 236 Q0 168 182 236 M-195 253 Q2 192 190 253 M-237 318 Q-13 259 236 318','none','@metal',12)
    for a in [-117,-66,0,66,117]:
        group(a,107+int(abs(a)*.23),.8, -a/10)
        path('M0 -28 Q9 35 35 50 Q5 68 0 95 Q-13 57 -32 51 Q-5 34 0 -28','@metal',ink,4)
        end()
    path('M-119 13 Q-41 -33 44 2 Q-122 9 -126 184 L-164 245 L-148 80Z',mist,'none',1,.35)
    path('M82 324 L23 220 L46 175 L10 129 L2 45 L27 127 L65 171 L48 215 L130 290Z',ink)
    end()
def city(x,y,z,tone):
    group(x,y,z)
    path('M-114 743 L-88 64 L-132 12 Q-54 -9 -46 -189 L-24 -137 L0 -418 L28 -160 L62 -216 Q44 -16 141 8 L102 61 L112 741Z',tone)
    for j in range(4):
        for x in (-52,-5,46):
            y=j*133+84
            path(f'M{x} {y} q-19 22 -12 80 h23 q5 -50 -11 -80',sun if j==0 and R(0,2) else sky,'none',1,.57)
    path('M-108 18 Q0 -12 109 18 L97 25 Q0 8 -108 18',mist)
    end()
def arch(x,y,z,tone):
    group(x,y,z)
    path('M-359 -1230 H360 V39 H304 C311 -434 218 -568 0 -717 C-224 -560 -318 -435 -302 39 H-359Z',tone)
    path('M-338 50 C-369 -511 -193 -606 0 -764 C189 -611 364 -477 333 50 M-307 -287 Q-209 -593 0 -701 Q272 -523 310 -275','none',mist,6,.49)
    for u in (-333,333):
        group(u,0)
        path('M-52 -339 L-102 -372 L-68 -305 L-48 -291 L-52 16 L-80 28 V76 H78 V27 L52 16 L46 -290 Q89 -322 94 -382 L50 -340Z','@tower',tone,6)
        path('M-62 -311 H61 M-47 -287 H48 M-28 -267 V7 M28 -267 V7 M-65 25 H62','none',mist,4,.4)
        end()
    end()
def clouds():
    for i in range(100):
        x,y=R(-200,2250),R(310,915);w=R(70,508)
        path(f'M{x} {y} q{w*.3} -24 {w} -7 q{-w*.61} -7 {-w} 7',mist,'none',1,.19)
def far_plate():
    start(2208,1152)
    path('M0 0H2208V1152H0Z','@sky')
    sx=[1410,870,1650,710,1010,1470,1600,740,1110][site]
    oval(sx,472,863,708,'@glow',.78)
    if site in (0,2,3,6,7):
        oval(sx,388,132,132,sun,.8)
        oval(sx,388,157,157,'none',.43,sun,2)
    clouds()
    for k in range(2):
        group(alpha=.27+.20*k)
        for i in range(12):
            x=i*215+R(-94,40);y=R(449,705)+k*125
            city(x,y,U(.35,.89),sky)
        for j in range(4):
            x=750*j-200
            path(f'M{x} 1170 V712 l45 -34 h687 l46 34 v458 h-102 q5 -380 -298 -412 q-299 53 -289 412Z',sky)
        end()
    oval(1050,850,1900,394,'@haze',.92)
    if site in (1,4,5,7,8):
        for i in range(4):arch(85+673*i,934,1.05,sky)
    for i in range(28):
        x,y=R(0,2210),R(150,661)
        group(x,y,U(.2,.75),R(-25,26),alpha=.59)
        path('M-28 -7 Q-10 -11 0 2 Q11 -13 29 -9 Q12 -7 2 9Z',sky)
        end()
    for i in range(8):
        x=R(0,2360);w=R(12,125)
        path(f'M{x} 0 h{w} l-481 911 h-{w*2}Z','@light','none',1,.43)
    save(0,2208,1152)
def effigy(x,y,z,flip=1):
    group(x,y,z,flip=flip)
    oval(0,-490,262,262,'none',.75,sun,7)
    oval(0,-490,240,240,'none',.7,sun,2)
    for a in range(0,360,30):
        group(0,-490,1,a)
        path('M-11 -264 L0 -305 L11 -262 L0 -244Z',sun)
        end()
    path('M-333 86 Q-199 -35 -229 -294 Q-247 -420 -118 -461 Q-150 -597 -196 -745 Q-107 -635 -40 -659 L-10 -815 Q33 -653 50 -653 Q91 -633 171 -760 L115 -580 L88 -417 Q229 -324 210 -203 L298 25Z','@rim',ink,8)
    path('M-153 -584 Q-166 -701 -49 -669 L-7 -718 L32 -663 L97 -675 L81 -563 L31 -449 L-54 -424Z','@rim',ink,7)
    path('M-122 -619 Q-64 -566 17 -565 L73 -613 L35 -514 L-5 -456 L-80 -519Z',ink)
    path('M-94 -581 L-28 -550 L-21 -531 Q-72 -540 -94 -581 M26 -542 L62 -574 L31 -530Z',sun)
    path('M-126 -442 Q-45 -395 95 -458 L144 -393 Q14 -384 -61 -291 Q-87 -387 -171 -394Z','@metal',ink,6)
    path('M-205 -318 Q-94 -275 -102 -23 M-135 -322 Q-59 -180 -103 45 M138 -301 Q101 -200 150 -23 M103 -365 Q3 -182 61 -56','none',ink,14,.64)
    path('M-256 -265 L-165 -212 L-14 -370 L45 -311 L-110 -126 Q-253 -128 -256 -265','@tower',ink,6)
    path('M-67 -391 L-25 -344 L-42 59 L-81 59Z','@metal',ink,6)
    path('M-154 -348 Q-49 -318 40 -348 L-9 -286 L-99 -286Z','@metal',ink,5)
    path('M60 -661 L18 -589 L34 -536 L-2 -491 M-167 -315 L-186 -272 L-137 -249 L-118 -210','none',ink,4)
    # Fractured pauldrons and layered stone fingers around the pommel.
    path('M80 -403 Q226 -419 272 -268 L209 -290 L180 -199 L139 -305 L61 -338Z','@rim',ink,7)
    path('M119 -380 Q210 -360 228 -304 L186 -324 L171 -265 L152 -341Z',edge,ink,5)
    path('M211 -213 L161 -129 L193 -152 L160 -72 L232 -165 L218 -138 L237 -149',edge,ink,5)
    path('M-189 -635 L-132 -576 L-125 -513 L-86 -497 L-117 -464 L-156 -490Z','@tower',ink,5)
    for j in range(4):
        group(-96,-309+19*j,1-j*.053,11)
        path('M-28 -2 Q-6 -24 51 -13 L71 2 L53 16 L-12 18Z','@rim',ink,4)
        end()
    path('M-103 -658 L-33 -621 L-48 -586 L-8 -558 M-34 -625 L4 -634 M134 -353 L161 -338 L147 -306 M157 -340 L191 -355 M-55 -249 L-41 -204 L-66 -186 L-49 -163','none',ink,4)
    for j in range(36):
        a,b=R(-115,25),R(-651,-615)
        path(f'M{a} {b}l6 8','none',edge,1,.55)
    for j in range(4):vine(R(-232,-106),R(-419,-314),U(.33,.89))
    end()
def water(x,y,z):
    group(x,y,z)
    path('M-142 833 Q-94 336 -99 0 Q4 26 127 -14 L156 803Z','@light',sun,3,.56)
    for i in range(47):
        a=R(-120,120);b=R(0,531)
        path(f'M{a} {b} l{R(-20,21)} {R(65,498)}','none',sun,U(.8,8),U(.06,.47))
    oval(5,770,438,99,'@glow',.56)
    end()
def wheel(x,y,z):
    group(x,y,z)
    for r,w,c in [(408,47,ink),(437,5,petal),(357,15,edge),(99,47,ink),(83,8,petal)]:
        oval(0,0,r,r,'none',1,c,w)
    for deg in range(0,360,24):
        group(rot=deg)
        path('M-22 -88 L-38 -361 L-74 -406 L-48 -467 L-25 -386 L31 -370 L42 -189 L14 -109Z','@tower',ink,6)
        path('M-3 -110 L-19 -329 L-5 -359 L16 -265Z',edge)
        end()
    end()
def shrine_tree(x,y,z):
    group(x,y,z)
    branch(-152,-80,1.48,1,ink)
    branch(119,-32,1.24,-1,ink)
    path('M-255 53 Q-53 4 -42 -223 Q-68 -448 -222 -712 Q-61 -554 -14 -478 L20 -786 L38 -508 Q98 -617 180 -650 Q-20 -399 93 -124 L193 40Z',ink)
    for i in range(175):
        x=R(-697,672);y=R(-695,-381)+int(x*x*.00048)
        group(x,y,U(.53,1.5),R(-20,22),alpha=U(.48,1))
        path('M-52 0 Q-11 -39 36 -14 L80 -9 Q56 12 15 12 Q-39 35 -66 14Z',random.choice([petal,edge,far]))
        for j in range(5):leaf(R(-47,57),R(-10,20),U(.2,.8),R(-175,175),random.choice([petal,mist,edge]))
        end()
    for j in range(13):vine(R(-590,579),R(-438,-356),U(.2,.86),tone=far)
    end()
def middle():
    start(2688,1248)
    for j in range(5):
        x=j*668
        if j in (0,4) or site in (1,4,7,8):
            arch(x,1045,1,sky)
    if site==0:
        effigy(843,984,1.06)
        water(1807,168,1.02)
        branch(2331,947,1.75,-1,sky)
    if site==1:
        for x in (449,1110,1992,2341):
            chain(x,0,435,.88,sky)
            bell(x,429,.52,R(-16,12))
        chain(1425,-57,371,1.6,ink)
        bell(1425,320,1.21,-13)
    if site==2:
        for i in range(8):
            x=i*433
            group(x,850-R(0,140),U(.6,.94),R(-23,24))
            path('M-105 390 L-80 -386 L-124 -426 L-65 -496 L-35 -479 L41 -545 L144 -439 L77 -377 L113 415Z','@rim',ink,5)
            path('M-94 -381 H89 M-61 -371 L-54 -46 M54 -371 L78 -30','none',ink,9)
            end()
        pennant(610,-81,1.3);pennant(2080,163,.83)
        branch(230,898,1.3,1,sky)
    if site==3:
        for x in [370,1580,2144]:
            chain(x,0,624,1.5,ink)
            group(x,587,1,R(-24,24))
            path('M-160 0 L181 0 L123 61 L131 246 L68 205 L21 327 L-47 274 L-103 362 L-133 43Z','@tower',ink,7)
            path('M-120 21H136 M-83 52V201 M-28 84L-40 221','none',mist,6,.43)
            end()
        # A ruined astronomical dial hangs over the chasm.
        group(940,729,1,-21)
        for radius,weight,c in [(415,37,ink),(406,6,petal),(370,4,ink),(274,21,ink),(257,6,petal)]:
            path(f'M-{radius} 0 A{radius} {radius} 0 1 1 {int(radius*.62)} {int(radius*.79)}','none',c,weight)
        for a in range(-87,110,6):
            group(rot=a)
            path('M0 -367 V-344','none',ink,5)
            if a%30==3:
                path('M0 -381 L29 -328 L0 -270 L-25 -324Z','@metal',ink,5)
                path('M0 -352 L13 -325 L0 -298 L-12 -327Z',ink)
            end()
        for a in range(0,360,45):
            group(rot=a)
            path('M0 -260 Q8 -106 61 -66 L0 -8 L-64 -67 Q-17 -125 0 -260','@rim',ink,5)
            end()
        oval(0,0,79,79,'@metal',1,ink,7)
        oval(0,0,57,57,ink)
        end()
    if site==4:
        for x in (126,729,1980,2510):
            group(x,0)
            for y in range(140,1120,123):
                path(f'M-198 {y}v-123h388v123','@stone',ink,3)
                u=-181
                while u<163:
                    h=R(44,115);w=R(12,29)
                    group(u,y,1,R(-3,11))
                    path(f'M0 0v-{h}h{w}v{h}Z',random.choice([far,edge,sky,ink]),ink,3)
                    path(f'M1 {-h+12}h{w-2}M3 -10h{w-4}','none',petal,3,.65)
                    end();u+=w+2
                path(f'M-209 {y}h411','none',ink,13)
            end()
        effigy(1311,1011,.9,-1)
    if site==5:
        for j in range(6):water(104+j*492,R(-60,137),U(.7,1.37))
        wheel(1566,766,1.08)
        vine(321,0,2);vine(2000,0,1.64)
    if site==6:
        shrine_tree(1360,985,1.23)
        branch(280,780,1.2,1,sky);branch(2380,960,1.58,-1,sky)
    if site==7:
        for x,s in ((570,1),(2120,-1)):effigy(x,946,1.18,s)
        for x in (141,945,1640,2502):pennant(x,0,1)
        chain(1340,-37,432,1.2,ink);bell(1340,411,.86,7)
    if site==8:
        for x in (435,762,1780,2091):pennant(x,0,1.19)
        for j in range(13):
            x=R(135,2520);y=R(485,957)
            group(x,y,U(.8,1.45),R(-23,21))
            path('M-8 372 L-22 0 L-87 -18 L-103 -59 L-9 -38 L0 -210 L15 -42 L103 -71 L66 -6 L21 0 L17 372Z','@rim',sky,5)
            end()
    # Keep the distinct landmarks softly behind the playable silhouettes.
    oval(1360,1020,1930,481,'@haze',.85)
    for x in [20,2651]:
        for j in range(4):vine(x+R(-116,127),R(0,107),U(.9,2))
    for j in range(18):
        x=R(-80,2688)
        path(f'M{x} 0 h{R(8,125)} l-471 1100 h-{R(32,198)}Z','@light','none',1,.19)
    if site in (0,5,6):
        path('M0 919H2688V1248H0Z','@tower')
        for j in range(240):
            x=R(0,2688);y=R(925,1219)
            oval(x,y,R(8,118),R(1,5),random.choice([sun,mist,ink]),U(.09,.41))
    save(1,2688,1248)
def stone(x,y,w,h,ledge):
    group(x,y)
    if ledge:
        if site in (1,3,4,5):
            for pos in (37,w-44):
                chain(pos,-745-y,y+735,.62,sky)
                oval(pos,0,23,18,ink,1,edge,5)
        else:
            for s in (-1,1):
                group(w*.5,33,flip=s)
                path('M0 42 Q78 116 204 133 Q103 93 80 0Z',ink)
                end()
        path(f'M0 0 H{w} l-28 41 -64 14 -39 46 -53 -24 -32 46 -44 -52 -69 5 -34 -34Z','@stone','070812',6)
        for i in range(5):
            x=R(81,w-85)
            path(f'M{x-40} 38 l44 {R(34,97)} 44 -59',ink)
        if site in (0,4,6):vine(w-80,31,.32)
    else:
        path(f'M0 0 H{w} V{h} H0Z','@night')
        for row in range(3):
            x=0;v=48+row*129
            while x<w:
                r=min(w,x+R(133,407))
                path(f'M{x} {v}h{r-x}l-3 118 -{max(0,r-x-12)} 6 -10 -19Z',ink,'090a15',6,.86)
                path(f'M{x+13} {v+11}h{max(0,r-x-59)}l-23 4 -35 2 -23 9Z',edge,'none',1,.55)
                x=r
        for j in range(0,w-235,244):
            group(j+122,85)
            path('M-117 -28 Q-53 -12 0 81 Q62 -16 117 -28 Q2 53 0 161 Q-22 52 -117 -28','090a14')
            path('M-84 -18 Q-25 0 0 52 Q46 -13 89 -18 Q40 4 0 78 Q-38 7 -84 -18',edge)
            path('M0 -37 L25 -5 L0 33 L-25 -5Z',ink,edge,2)
            end()
        if w>750:
            for j in range(w//162):
                grass(R(36,w-36),0,U(.31,.99),ink,j%6==3)
    x=0
    while x<w:
        r=min(w,x+R(112,207)); v=R(34,59)
        path(f'M{x} 0l{r-x} 0 -4 {v-14} -26 8 -5 8 -{max(0,r-x-52)} 1 -15 -11Z','@rim','080b19',5)
        path(f'M{x+1} 0 H{r-3} l-18 6 -25 1 -14 5 H{x+21}Z',mist)
        if r-x>105:
            path(f'M{x+40} 4 l17 6 -9 9 37 19 -41 -12 8 -16Z',ink)
            for j in range(4):
                oval(R(x+17,r-20),R(15,v-6),R(1,7),R(1,4),ink,.7)
        x=r
    end()
def portal(x,y,kind):
    group(x,y)
    if kind==3:
        oval(0,-184,356,444,'@glow',.53)
        path('M-186 -5 L-114 -67 L-89 -249 L0 -434 L88 -245 L106 -66 L175 -5Z','@stone','090a15',8)
        path('M-92 -84 L-61 -240 L0 -386 L53 -249 L87 -76 L0 -136Z',ink,petal,4)
        oval(0,-210,99,99,'none',1,sun,4)
        for a in range(0,360,45):
            group(0,-210,1,a)
            path('M0 0 Q-31 -27 0 -86 Q30 -31 0 0','@metal',ink,4)
            end()
        path('M-193 -88 Q0 -27 193 -88 L143 -39 L134 -5 H-135 L-153 -52Z','@metal',ink,7)
        path('M-167 -63H162 M-112 -32H113','none',ink,8)
        for u in [-164,162]:grass(u,0,.96,ink,True)
    elif kind in (5,6):
        path('M-95 0 L-40 -51 L-56 -139 L-102 -192 Q0 -153 102 -192 L53 -134 L39 -61 L92 0Z','@metal',ink,6)
        path('M-60 -142 Q0 -113 62 -144 M-62 -26 H62','none',ink,11)
        oval(0,-181,87,12,sun)
    else:
        z=1.31 if kind==7 else 1
        group(z=z)
        path('M-219 0 L-184 -307 Q-160 -424 0 -532 Q165 -424 184 -307 L219 0Z','@stone',ink,9)
        path('M-143 0 Q-168 -380 0 -449 Q165 -346 143 0Z','090e1d',edge,10)
        path('M-149 0 Q-173 -368 0 -461 Q177 -363 149 0 M-177 -199 Q-208 -415 0 -501 Q201 -412 176 -200','none',petal,3)
        oval(0,-78,168,230,'@flame',.45)
        for u in [-1,1]:
            group(0,0,flip=u)
            path('M130 0 L151 -320 L192 -393 L195 -327 L245 -358 L201 -255 L212 -37 L245 0Z','@stone',ink,7)
            path('M147 -259 L178 -231 L212 -265 L174 -205Z M135 -61 L208 -61 L226 -41 L135 -35Z','@metal',ink,3)
            end()
        path('M-94 -504 L-27 -503 L0 -597 L32 -504 L95 -516 L0 -412Z','@metal',ink,6)
        path('M-16 -492 L0 -546 L16 -492 L0 -460Z',sun,ink,6)
        end()
        if kind==4:
            branch(-280,-166,.84,1,ink)
            for i in range(17):frond(R(-193,195),-5,U(.9,2.4),R(-51,51),random.choice([edge,ink]))
            for i in range(7):vine(R(-122,179),-432,U(.73,1.3))
        else:
            for i in [-1,1]:frond(i*186,2,1.05,i*37,ink)
    end()
def front():
    start(3360,1400,'viewBox="-180 -735 5040 2100"')
    for x,f in [(-111,1),(4751,-1)]:
        group(x,0,flip=f)
        path('M-77 -808 L189 -789 L203 -183 L422 -41 Q96 -67 76 352 L57 899 H-111Z','@stone',ink,8)
        path('M89 -650 L109 -188 L243 -50 L127 -81 Q79 -6 66 133','none',edge,12)
        branch(-108,80,.95,1,ink)
        for j in range(5):vine(R(119,351),R(-210,-72),U(.6,1.69))
        end()
    for j in range(24):
        x=R(-50,4680)
        if site in (1,3,7,8):
            if j%5==0:chain(x,-728,R(520,957),U(.51,1.08),ink)
        else:vine(x,-650,U(.79,2.56))
    # Broken masonry and little clusters of offerings along the walkable edge.
    for j in range(5):
        x=R(175,4400)
        if site==3 and 903<x<3480:continue
        group(x,904,U(.63,1.1))
        for n in range(R(3,10)):
            group(R(-112,114),-7,U(.41,1.3),R(-17,17))
            path('M-73 8 L-63 -43 L-27 -73 L49 -67 L87 -5Z','@stone',ink,4)
            path('M-63 -43 L-21 -74 L49 -67 L17 -49Z',edge)
            end()
        grass(67,-5,.74,ink,True)
        end()
    for name,x,y,*v in rooms[site]:
        if name=='stone':stone(x,y,*v)
    for name,x,y,*v in rooms[site]:
        if name=='feature' and v[0]:portal(x,y,*v)
    for j in range(54):
        x=R(-160,4720)
        if site==3 and 936<x<3340:continue
        group(x,R(1240,1330),U(.58,1.54),R(-47,44))
        path('M-141 372 Q-24 2 -122 -101 Q-109 -54 -53 -31 L0 -211 L55 -41 L121 -78 L63 -16 L106 267Z','080a16')
        end()
    for j in range(82):
        x=R(-80,4750)
        if site==3 and 955<x<3330:continue
        y=R(985,1230)
        frond(x,y,U(.54,1.45),R(-68,74),random.choice(['070915','090b19',ink]))
    for x in (-111,4628):
        for j in range(9):frond(x+R(-105,162),963,U(.79,2.02),R(-57,53),ink)
    save(2,3360,1400)

def bind(lib,name,res,*args):
    fn=getattr(lib,name);fn.argtypes=args;fn.restype=res;return fn
rsvg=c.CDLL('librsvg-2.so.2');cairo=c.CDLL('libcairo.so.2');glib=c.CDLL('libgobject-2.0.so.0')
lz=c.CDLL('liblz4.so.1')
P,I=c.c_void_p,c.c_int
def save(n,w,h):
    file=out/f'{site}-{n}.svg'
    file.write_text('\n'.join(svg)+'</svg>')
    doc=bind(rsvg,'rsvg_handle_new_from_file',P,c.c_char_p,P)(str(file).encode(),None)
    assert doc,file
    surf=bind(cairo,'cairo_image_surface_create',P,I,I,I)(0,w,h)
    ctx=bind(cairo,'cairo_create',P,P)(surf)
    assert bind(rsvg,'rsvg_handle_render_cairo',I,P,P)(doc,ctx)
    bind(cairo,'cairo_surface_flush',None,P)(surf)
    src=bind(cairo,'cairo_image_surface_get_data',P,P)(surf)
    size=w*h*4
    buf=c.create_string_buffer(size+size//128+64)
    used=bind(lz,'LZ4_compress_HC',I,P,P,I,I,I)(src,buf,size,len(buf),5)
    assert used>0
    offsets.append(pack.tell())
    pack.write(buf[:used])
    bind(cairo,'cairo_destroy',None,P)(ctx)
    bind(cairo,'cairo_surface_destroy',None,P)(surf)
    bind(glib,'g_object_unref',None,P)(doc)
with open('assets/ruins.tmp','wb') as pack:
    offsets=[]
    pack.write(bytes(28*4))
    for site,palette in enumerate(palettes):
        sky,mist,far,ink,edge,petal,sun=palette.split()
        random.seed(137*site+1719)
        R,U=random.randint,random.uniform
        far_plate();middle();front()
        print(site,pack.tell(),flush=True)
    offsets.append(pack.tell())
    pack.seek(0);pack.write(struct.pack('<28I',*offsets))
Path('assets/ruins.tmp').replace('assets/ruins.bin')
