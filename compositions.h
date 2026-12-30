#pragma once
// Structural profiles follow the walkable spans of the approved IntGrid.
// Place the recessed masonry behind the deck, retaining its original contact line.
inline void Gallery::structures(const Motion &m) {
    using namespace Ruins;
    static constexpr int kit[]={0,3,1,1,3,0,2,3,4,4};
    int first=106+4*kit[profileOf(site)], widthRoom=level(site).w;
    // Rear supports end inside the lower course. They never become solid.
    auto support=[&](int id,int x,int top,int bottom,int w,int alpha=155){
        put(id,x,bottom+24,w,alpha,1,bottom-top+34);
    };
    auto vault=[&](int x,int feet,int span,int alpha=126){
        // Parallax about the local vanishing point, not the world origin.
        put(first+3,x-x/10,feet-(feet-720)/10,span,alpha,.90f);
    };
    auto wing=[&](int side,int top,int extent){
        int w=extent+72;
        put(first+side,side?widthRoom+72-w/2:w/2-72,top+13,w,216);
    };
    auto base=[&](int a,int b,int y){
        put(first+2,(a+b)/2,y+12,b-a+24,204);
    };
    switch(site){
    case Spring:
        vault(1320,1465,1350,98);
        wing(1,672,995); wing(0,1456,764);
        base(2816,3840,1664);
        break;
    case Bell:
        vault(1540,2110,1740);
        wing(0,1664,864); wing(1,1184,960);
        support(9,1504,1280,2072,306);
        support(29,1180,1472,2072,162);
        base(1280,1728,1280);
        break;
    case Bridge:
        vault(2920,1950,1080,193);
        wing(0,1184,926); wing(1,1184,1110);

        break;
    case Steps:
        wing(0,704,544); wing(1,1184,544);
        wing(1,1728,896); wing(0,3104,816);
        wing(1,4064,736);
        support(55,697,1360,1730,310);
        support(54,2080,1728,2376,390);
        support(55,858,2896,3520,-458);
        support(54,1500,3520,4590,553,120);
        break;
    case Archive:
        vault(1576,2810,1460,194);
        wing(0,2096,576); wing(1,1664,928);
        support(9,1130,1616,2080,229);
        support(29,2520,752,1296,153);
        support(9,3742,1360,1952,230,120);
        base(848,2304,2080); base(2320,2896,752);
        break;
    case Canal:
        vault(2600,2150,1270,176); vault(5540,2450,944,132);
        wing(0,1712,1168); wing(1,2144,676);
        support(9,2660,1152,1940,264);
        support(30,4060,1680,2320,209);
        base(2272,3024,1152); base(5152,5936,2032);
        break;
    case Garden:
        vault(2040,2820,1670,176);
        wing(0,1664,736); wing(1,688,1120);
        wing(1,1488,1184);
        support(55,1300,1024,2340,611,122);
        support(30,2280,2128,2790,290);
        put(16,1396,1045,183,213,1,362,true);
        put(72,2224,2140,-148,198,1,260,true);
        base(1088,1584,1024); base(2064,2448,2128);
        break;
    case Choir:
        vault(2420,2640,2150,145);
        vault(4410,2100,1180,118);
        wing(0,2144,704); wing(1,2032,832);
        support(9,4540,1280,2260,327);
        support(29,5190,1136,2048,204,135);
        support(9,1160,2160,2500,164);
        base(4896,5328,1136);
        break;
    case Vigil:
        vault(1650,1690,1600,162);
        wing(0,1184,880); wing(1,1456,576);
        support(29,1320,928,1616,173);
        support(29,1904,928,1696,181);
        base(1216,2032,928);
        break;
    case Shrine:
        vault(1440,1210,1680,134);
        if(!m.sanctum) base(736,1376,1184);
        break;
    }
}

// Indices follow arte/regiao/manifesto.json. region_art.py checks their order.
// Resolve the visible runs of each block, suppressing internal horizontal edges.
inline void Gallery::terrain(const Motion &m,int softening,bool scatter) {
    using namespace Ruins;
    const bool pilot=level(site).blockout;
    bool wild=site==Garden || site==Steps || site==Canal;
    int materialId=wild?22:21;
    auto &tile=art[materialId];
    auto pixels=material(materialId,softening,pilot?site:-1);
    for(auto b:m.layout()) {
        if(b.ledge) continue;
        int l=sx(b.x),r=clamp(sx(b.x+b.w),0,width);
        int top=clamp(sy(b.y),0,height),end=clamp(sy(b.y+b.h),0,height);
        if(l>=r || r<=0 || end<=top) continue;
#ifdef REGION_AUDIT
        visible[wild?22:21]=true;
#endif
        // Sample the same material across adjoining blocks, with no per-block reset.
        for(int y=top;y<end;y++) {
            auto row=pixels+((y+view.project(view.cy)+4096)%tile.h)*tile.w;
            for(int x=l<0?0:l;x<r;){
                int u=(x+view.project(view.cx)+4096)%tile.w;
                int n=clamp(r-x,0,tile.w-u);
                memcpy(view.buf+y*width+x,row+u,n*4);
                x+=n;
            }
        }
    }
    // Local silhouette breaks. Ends are attached to the dark side of the
    // channel, not extra foliage suspended above the walkable silhouette.
    if(!pilot && !m.sanctum && scatter) {
        if(site==Archive){
            put(9,1740,1869,154,163,1,526);
            put(62,1713,1349,163,207,1,292,true);
            put(48,3376,1166,-402,196,1,581,true);
        }else if(site==Steps){
            put(53,692,1364,-228,215,1,218,true);
            put(19,2236,1735,245,218,1,293,true);
            put(53,1480,2753,336,209,1,268,true);
            put(53,822,3110,-312,197,1,226,true);
            put(19,2080,4070,224,232,1,163,true);
        }else if(site==Canal){
            put(39,2446,1155,284,228,1,269,true);
            put(39,3224,1553,-230,197,1,241,true);
            put(39,4782,1890,332,208,1,264,true);
            put(39,1739,952,214,216,1,192,true);
        }else if(site==Garden){
            put(72,710,1493,248,236,1,274,true);
            put(39,1482,1025,-261,222,1,327,true);
            put(16,2440,1280,-198,235);
            put(56,1620,1923,391,238,1,352,true);
            put(39,2411,2336,213,235,1,252,true);
            put(72,3445,1699,-268,224,1,252,true);
        }
    }
    // Embed the slate needles in the four otherwise rectangular solid cores.
    // Their shoulders fall away below the surface, leaving the actual lip intact.
    if(!pilot && site==Steps && !m.sanctum){
        put(110,1073,1345,312,232,1,333,true);
        put(111,1792,1954,386,220,1,298,true);
        put(110,1066,2657,354,221,1,220,true);
        put(111,1980,3185,341,222,1,357,true);
    }
    // The central pier is solid. Place its relief above the infill but
    // below the collision-aligned coping and side trims.
    if(site==Bridge) {
        // Build the crossing in bays. Expose the rock only at the fractured middle pier.
        put(112,2864,1196,944,192,1,510);
        put(47,2184,1188,552,220,1,456,true);
        put(47,3648,1188,-565,224,1,484,true);
        put(48,2688,1186,544,200,1,443,true);
        put(48,3190,1188,-500,207,1,545,true);
        put(51,2718,1642,440,178);
    }
    if(site==Steps){
        // Painted courses sit inside the solid foundation and below the walkable lip.
        put(127,854,3384,1440,188,1,1176);
        put(127,1096,2217,-988,103,1,742);
        put(127,843,6400,1664,197,1,2096);
        put(127,2704,6400,-1552,171,1,1648);
        put(127,4944,6400,1550,175,1,1248);
        put(127,4702,4538,-496,177,1,578);
        put(112,4760,3965,438,187,1,324);
    }
    if(!pilot && site==Choir) put(120,2656,2620,1520,160);
    if(site==Shrine && !m.sanctum) put(124,2096,1194,1408,186);
    // Overlap the wall face only on sides adjoining open air. Clip each
    // interval to the neighbouring blocks so pillars never cross a doorway.
    for(auto b:m.layout()) {
        if(b.ledge || b.h<96 || sy(b.y+b.h)<0 || sy(b.y)>height) continue;
        for(int d:{-1,1}) {
            int x=d<0?b.x:b.x+b.w;
            if(sx(x)<-92 || sx(x)>width+92) continue;
            int bottom=b.y+b.h;
            for(int y=b.y;y<bottom;){
                int next=y,stop=bottom;
                for(auto p:m.layout()) if(!p.ledge && (d<0?p.x+p.w:p.x)==x){
                    if(p.y<=y && p.y+p.h>next) next=p.y+p.h;
                    if(p.y>y && p.y<stop) stop=p.y;
                }
                if(next>y){y=next;continue;}
                int h=stop-y;
                if(h>=95){
                    int w=clamp(b.w+16,48,wild?120:86);
                    int n=1+h/(pilot?685:394);
                    for(int k=0;k<n;k++){
                        int base=y+h*(k+1)/n;
                        put(wild?30:29,x-d*(w/2-14),base+5,w*d,207,1,h/n+9);
                    }
                }
                y=stop;
            }
        }
    }
    // Break up the exposed soffits. Skip internal joins, tiny steps and
    // traversable ledges. Pendants have no collision or interaction.
    for(auto b:m.layout()) {
        int y=b.y+b.h;
        if(b.ledge || b.w<80 || sy(y)<-300 || sy(y)>height || m.sanctum) continue;
        for(int x=b.x;x<b.x+b.w;) {
            int next=x, end=b.x+b.w;
            for(auto p:m.layout()) if(!p.ledge && p.y==y){
                if(p.x<=x && p.x+p.w>next) next=p.x+p.w;
                if(p.x>x && p.x<end) end=p.x;
            }
            if(next>x) {x=next; continue;}
            int span=end-x;
            if(span>(site==Steps?181:82)) {
                int count=1+span/(site==Steps?910:pilot?570:353);
                for(int i=0;i<count;i++) {
                    int w=span/count, at=x+w*i+w/2;
                    unsigned key=unsigned(at/24+y/16)+roomSeed(site)*13u;
                    int id=wild ? (site==Garden?16:key%3?53:19) : (key%2?25:26);
                    int h=clamp(w/2,78,site==Steps?169:199);
                    put(id,at,y-h/3,(w+26)*(key%2?-1:1),site==Steps?150:183,1,h,true);
                    if(!scatter && key%3==0) put(site==Garden?72:16,at-24,y-20,109,176,1,156,true);
                }
            }
            x=end;
        }
    }
    auto edge=[&](int from,int to,int y,bool ledge) {
        int length=to-from,mid=(from+to)/2;
        if(length<1 || sx(to)<-210 || sx(from)>width+210 || sy(y)<-450 || sy(y)>height+280) return;
        unsigned key=(unsigned(from*13+y*29)+roomSeed(site)*111u)/16;
        if(pilot && ledge){
            const int h=clamp(length/5,42,116);
            const int id=site==Steps?112:site==Choir?124:108;
            for(int i=0,n=(length+959)/960;i<n;++i){
                int a=from+length*i/n,b=from+length*(i+1)/n;
                put(id,(a+b)/2,y,b-a+8,256,1,h);
            }
            return;
        }
        int n=pilot?(length+619)/620:(length+426)/427;
        for(int i=0;i<n;i++){
            int a=from+length*i/n, b=from+length*(i+1)/n;
            int id=ledge?(wild?24:27):(wild?24:23);
            if(ledge && scatter && b-a>=155) {
                if(site==Garden) id=116;
                if(site==Canal) id=108;
                if(site==Steps) id=112;
                if(site==Choir || site==Shrine) id=124;
            }
            int w=b-a;
            if(w<94) id=24;
            int h=clamp(w*(id==27?22:29)/100,23,111);
            if(!scatter && ledge && w>164 && !wild && site!=Shrine && (key+i)%3!=2)
                put((key+i)%2?25:26,(key+i)%2?a+72:b-72,y+12,156,135,1,211);
            if(!scatter && ledge && wild && w>210 && (key+i)%2)
                put(30,(key+i)%4==1?a+75:b-75,y+137,(key+i)%4==1?142:-142,158,1,126);
            if(!pilot) Nascente::lightPool(view,sx((a+b)/2),sy(y)+h/3,view.project(w)*2/3,h/2,0xff03071b,150);
            // The front fascia is always darker than the contact ridge.
            if(ledge && wild && scatter){
                unsigned saved=tint;
                tint=site==Garden?0x838e74:site==Canal?0x728ba1:0x9592b8;
                // Reveal the irregular underside instead of a second straight strip.
                int side=(key+i)%2?1:-1;
                int lip=(a+b)/2;
                if(site==Steps){
                    int fracture=(key+i)%3==1?19:53;
                    put(fracture,lip,y+9,side*(w+13),252,1,clamp(h*2,92,fracture==19?140:210),true);
                }else if(site==Garden){
                    put(56,lip,y+14,side*w,246,1,clamp(h*2,98,197),true);
                }else{
                    put(side==1?25:26,lip,y+14,w,219,1,clamp(h*2,90,176),true);
                }
                tint=saved;
                h=clamp(h*3/4,28,82);
            }
            put(id,(a+b)/2,y,(i%2?-1:1)*(w+(id==27?10:14)),256,1,h);
        }
        if(pilot || site==Shrine || length<145) return;
        if(!ledge && length>190 && key%4!=1) {
            int side=key%2?1:-1;
            put(wild?15:28,side==1?from+51:to-51,y+57,side*121,193,1,96,true);
        }
        int x=key%2 ? from+40:to-40;
        if((key%4)==1 || (wild && key%3==0))
            put(site==Garden?72:16,x,y+6,(key%2?1:-1)*(59+int(key%85)),190,1,0,true);
        if(!scatter && (key%3==0 || wild) && length>=210) {
            int leaf=wild?(site==Garden?70:site==Canal?67:52):site==Archive?59:site==Bridge?51:15;
            put(leaf,x,y+7,(key%2?-1:1)*(69+int(key%80)),203);
        }
        if(!ledge && length>550) {
            put(wild?30:29,mid,y+357,153,153,1,305);
            put(16,from+73,y+6,97,202);
        }
    };
    for(auto b:m.layout()) {
        if(b.y<=0 && !m.sanctum) continue;
        int x=b.x, end=x+b.w;
        if(b.ledge) {edge(x,end,b.y,true);continue;}
        while(x<end) {
            int next=x,until=end;
            for(auto p:m.layout()) if(!p.ledge && p.y+p.h==b.y) {
                if(p.x<=x && p.x+p.w>next) next=p.x+p.w;
                if(p.x>x && p.x<until) until=p.x;
            }
            if(next>x) x=next;
            else {edge(x,until,b.y,false); x=until;}
        }
    }
}

#include "pilot_art.h"
inline void Gallery::compose(const Motion &m, const Ruins::WorldEvents *events) {
    using namespace Ruins;
    auto &l=level(site);
    if(l.blockout){pilotCompose(false);return;}
    structures(m);
    if(!m.sanctum) {
        unsigned saved=tint;
        tint=site==Canal?0x9dcbda:site==Garden?0xbbc994:site==Steps?0xc2b7d7:0xd8c9ca;
        relief(m);
        tint=saved;
    }
    auto far=[&](int id,int x,int y,int w,int a=140){
        // On console, mist and beams come from the atmosphere and particle
        // systems. Avoid drawing overlapping mist cards over the panorama.
        if(reducedGraphics&&(id==98||id==99))return;
        put(id,x,y,w,a,.65f);
    };
    auto hang=[&](int id,int x,int y,int w,int a=226){put(id,x,y,w,a,1,0,true);};
    auto light=[&](int x,int y,int w){far(99,x,y,w,90);};
    auto flame=[&](int x,int y,int w){
        put(102,x,y,w,230); lamp(x,y-25,94);
    };
    switch(site) {
    case Spring:
        far(98,1400,1530,950); far(98,2295,2360,1190);
        put(34,1425,1256,326,224);
        put(36,1417,1249,173);
        put(94,1424,1204,72,213,1,159);
        put(96,1426,1204,116);
        put(37,2946,1675,294,185);
        put(38,1107,1416,106);
        put(38,2140,1352,-78);
        put(97,2070,2774,472);
        break;
    case Bell:
        far(41,718,1550,595); far(41,2120,1525,-478);
        light(1420,1340,1230);
        // Hoist the bell clear of the balcony and leave the cue rings unobstructed.
        hang(40,1768,992-(art[40].ay-4)*409/art[40].w,409,224);
        hang(42,1993,497,305,194);
        put(44,1648,1288,169);
        hang(42,677,95,284); hang(11,2590,180,201,184);
        put(43,3074,1188,358,176);
        put(44,2563,2634,256);
        hang(45,2771,1174,168); hang(45,405,1662,-135);
        put(100,529,1374,193); lamp(528,1250,155);
        put(100,2470,2465,143); lamp(2470,2387,122);
        far(10,1597,2600,771,128);
        break;
    case Bridge:
        far(48,1062,1255,879); far(48,3512,1370,-847,113);
        far(98,2003,1558,1280); light(2917,1300,908);
        for(int x:{731,2042,3748,4996}) {
            put(46,x,1194,305,187);
            put(47,x,1673,x==3748?-453:453,154,1,499);
        }
        put(49,1912,1193,158); put(49,3886,1193,-154);
        hang(50,4216,440,235); hang(50,1002,445,-177);
        put(51,5470,1192,280); put(51,1386,1827,-151);
        far(9,2758,1918,315,135);
        hang(50,2088,1187,-181); hang(50,3712,1187,159);
        put(49,818,1192,-123); put(48,1134,1618,664,144,1,447);
        put(51,4203,1606,234,191);
        break;
    case Steps:
        far(54,742,2060,823); far(55,2042,2876,703);
        far(54,1350,3740,-893,112); far(98,1615,2811,1345);
        hang(53,680,0,579); hang(19,2360,0,561,165);
        hang(56,371,704,344); hang(56,2390,1727,-389);
        hang(53,632,3872,-278,190);
        put(57,2394,1739,234);
        put(52,2186,1741,152);
        put(57,1030,2345,-311); put(51,807,2340,224);
        put(57,1581,3886,294); put(52,1376,3880,-167);
        put(53,1606,3873,334,183,1,186,true); put(57,200,3112,-216);
        put(52,1432,1940,155); put(52,2610,4072,-274);
        put(31,2483,4552,602,154); put(32,398,4581,698,152);
        break;
    case Archive:
        far(13,876,2009,585); far(58,2328,2048,620,166);
        far(63,3321,1750,432); light(1898,2029,915);
        put(58,1206,2087,358,218); put(58,4712,1673,-365,196);
        put(59,1128,1621,164); put(60,2164,2086,162);
        put(61,2418,759,162); put(63,438,2101,268,197);
        hang(62,2801,747,250); hang(62,1463,72,-310);
        hang(12,1830,958,122); flame(1829+int(206*Light::lampSwing(seconds)),1189,32);
        put(59,3988,1573,-185);
        put(13,3254,1738,264,185); put(59,3460,1736,142);
        hang(62,3298,1728,-157,194);
        break;
    case Canal:
        far(68,1187,1858,1192); far(68,3495,2106,-1300);
        far(68,5168,1806,1057,110);
        put(64,457,2339,319,235); put(65,6524,2152,454,194);
        for(int x:{1990,3550,5570}) {
            int y=x==1990?2112:x==3550?2144:2032;
            put(95,x,y,573,146,1,781);
            put(96,x,y,251,211); put(97,x,y,455,217);
            put(66,x+178,y+12,227,207);
        }
        put(65,2914,1160,-286,176);
        put(64,4272,2106,244,193);
        hang(39,2886,1154,211,198);
        put(67,749,2344,187); put(69,230,2340,123);
        put(69,6261,2151,-149); put(67,4328,2102,-217);
        far(98,2604,2282,1313); far(98,4570,2168,1253);
        break;
    case Garden:
        far(75,1061,1965,749); light(2070,1673,1313);
        put(75,3081,701,525,205);
        hang(72,2815,685,-289,201); hang(16,3218,690,228,218);
        put(73,3467,1709,242,218);
        put(74,545,1671,219); put(73,1480,2342,260);
        put(70,1249,1034,253); put(71,2854,1497,-286);
        put(71,3279,695,167); put(72,367,1669,-220);
        put(18,2663,1497,128); put(17,180,1675,189);
        put(73,2509,2792,-273); far(10,1845,2600,731,76);
        break;
    case Choir:
        far(80,2274,1544,827,176);
        hang(77,2026,682,228,184); hang(77,3045,549,-174,193);
        put(78,5366,1608,-324,192); light(2480,2336,1300);
        far(78,1176,2256,554); far(78,3215,2246,-603);
        put(76,1710,2616,611,160); put(76,3698,2617,-581,167);
        hang(77,4035,759,133); hang(79,806,92,228); hang(79,4565,1261,159);
        hang(14,2798,132,254,155);
        for(int x:{1458,3991}) {put(81,x,2614,181); flame(x,2491,35);}
        put(81,411,2148,165); flame(411,2036,35);
        break;
    case Vigil:
        far(86,2274,1219,554); far(10,3454,1532,739);
        put(86,4494,1351,288,191);
        put(85,4342,1350,130); put(87,4675,1356,-170);
        put(82,2802,1159,239); lamp(2846,953,150);
        put(83,2928,1154,246); put(84,1821,931,152);
        put(85,435,1191,189); put(85,5472,1461,-205);
        put(87,1318,936,155); put(87,4922,1609,-180);
        put(97,1546,948,411); far(98,3158,1701,1060);
        break;
    case Shrine:
        far(89,1440,795,780,183); light(1278,1115,1040);
        for(int side:{-1,1}) {
            put(88,1440+side*1252,1200,-side*471,204);
            put(90,1440+side*984,1197,-side*375,187);
            put(93,1440+side*1000,518,-side*671,194);
            hang(91,1440+side*883,196,241);
            int x=1440+side*1152;
            put(92,x,1191,178); put(101,x,1091,74);
            lamp(x,1063,115,0xff64f1e5);
        }
        break;
    default: break;
    }
    // Match exit trim to the actual trigger. Secret doors stay unmarked.
    if (!m.sanctum) for(int i=0;i<l.n;i++) {
        auto &p=l.points[i];
        if(p.kind!=Exit || p.target<0)continue;
        if(sx(p.x)<-400 || sx(p.x)>width+400 || sy(p.y)<-180 || sy(p.y)>height+500)continue;
        int inside=p.side==Right?-1:1;
        if(!p.visible(m.flags,events)){
            if(p.id==Interactive::concealedDoor && (site==Archive||site==Garden))continue;
            put(16,p.x+inside*57,p.y-431,inside*235,215);
            put(103,p.x+inside*69,p.y-78,109,149);
            continue;
        }
        // A material and a wash of colour from the destination at the threshold.
        static constexpr int motif[]={37,20,51,52,59,87,70,85,87,38};
        static constexpr unsigned haze[]={0x78daba,0xfbb265,0x9ca8ec,0xab88ed,0xe4a76c,
                                           0x70cadd,0xbada76,0xcd8baf,0xe7bb81,0xffdf9f};
        bool vertical=p.side==Top||p.side==Bottom;
        int rim=vertical?p.w/2+38:109;
        int lightY=p.y-(p.side==Bottom?42:212);
        const int localProfile=profileOf(site), targetProfile=profileOf(p.target);
        const bool open=p.open(m.flags,events) && (!walker || walker->knows(p.need));
        const unsigned seam=blend2(haze[localProfile],haze[targetProfile],128)|0xff000000;
        if(open){
            lamp(p.x,lightY,249,seam);
            if(vertical){
                for(int side:{-1,1})
                    put(motif[targetProfile],p.x+side*rim,p.y+(p.side==Bottom?-17:106),side*117,171);
            }else{
                put(motif[localProfile],p.x+inside*500,p.y+6,inside*164,181);
                put(motif[targetProfile],p.x+inside*rim,p.y+6,inside*140,212);
            }
            put(103,p.x+inside*41,lightY+62,174,133);
        }else{
            if(vertical)put(56,p.x,p.y-94,p.w,248,1,146,true);
            else put(65,p.x,p.y+9,inside*298,245,1,406);
        }
        if(p.side==Top || p.side==Bottom) {
            // Frame the joint without drawing a false sill across the opening.
            int dir=p.side==Top?1:-1;
            int foot=p.y+(dir==1?9:101);
            static constexpr int jamb[]={107,119,111,111,119,107,115,119,123,123};
            int stone=jamb[open?std::min(localProfile,targetProfile):localProfile];
            for(int side:{-1,1}){
                int x=p.x+side*(p.w/2+51);
                put(stone,x,foot-(dir==1?426:209),side*297,158,1,dir==1?451:252,true);
            }
        } else if(site!=Spring && (p.side==Left || p.side==Right)) {
            put(10,p.x,p.y+8,p.side==Left?414:-414,205);
            hang(12,p.x,p.y-378,68);
            lamp(p.x,p.y-254,93,open?seam:0xffeb8955);
        }
    }
    // Stagger airborne details independently of tile boundaries.
    if(!walker)for(int x=313;x<l.w;x+=729)
        for(int y=555;y<l.h+200;y+=804) {
            int fx=site==Garden?((x+y)%5?105:104):site==Bridge?104:103;
            far(fx,x+(y*7%339),y+(x*13%271),fx==104?38:141,191);
        }
}

inline void Gallery::foreground(const Motion &m) {
    if(Ruins::level(site).blockout){pilotCompose(true);return;}
    using namespace Ruins;
    if(m.sanctum) return;
    if(site==Spring) {
        put(39,1856,1347,185,226,1,0,true); put(39,2671,1509,-138,225,1,0,true);
        return;
    }
    auto &l=level(site);
    for(int i=0;i<l.n;i++) {
        auto &p=l.points[i];
        if(p.kind!=Exit || (p.side!=Left && p.side!=Right)) continue;
        bool left=p.side==Left;
        int id=site==Garden?70:site==Canal || site==Vigil?87:site==Archive?59:site==Steps?52:15;
        put(id,left?0:l.w,p.y+137,left?376:-377,182,1.08f);
    }
    // Near silhouettes use world-space attachment. Keep their centres
    // outside the play lane, not attached to screen corners.
    switch(site){
    case Bell: put(42,2860,364,-268,177,1,452,true); break;
    case Bridge: put(48,104,1390,-565,190); put(48,5690,1438,604,187); break;
    case Steps:
        put(52,198,1755,-398,223); put(51,92,3142,602,228);
        put(52,2831,4113,508,216); put(53,176,0,673,242,1,523,true); break;
    case Archive: put(13,4961,1713,-372,175); put(59,683,2316,327,208); break;
    case Canal: put(67,586,2448,410,216); put(87,5358,2515,-461,215); break;
    case Garden:
        put(56,284,560,666,222,1,529,true); put(70,21,1858,685,240);
        put(70,3748,2260,-691,236); put(72,3598,2218,-503,218); break;
    case Choir: put(79,507,925,-314,212,1,490,true); break;
    case Vigil: put(87,80,1316,400,214); break;
    case Shrine: put(93,68,427,520,210); put(93,2812,427,-520,210); break;
    default: break;
    }
    if(site==Garden || site==Bell) put(20,79,1780,326,199,1.08f);
}
