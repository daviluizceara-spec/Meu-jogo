#pragma once

// World-space staging. Recessed landmarks keep door mouths and combat lanes clear.
inline void Gallery::pilotCompose(bool foreground) {
    using namespace Ruins;
    enum { Aqueduct=126, Escarpment, ArchiveGallery, Masonry, Seam, Fountain,
           Crystal, Belfry, Sluice, FarAqueduct, FarAbyss, FarTower, Rose, Canopy };
    auto plane=[&](int id,int x,int y,int w,int opacity,float speed=1.f,int tall=0) {
        // Keep the anchor at its authored position when the camera centres on it.
        put(id,int(x*speed+Motion::viewW/2*(1-speed)),
            int(y*speed+Motion::viewH/2*(1-speed)),w,opacity,speed,tall);
    };
    auto pier=[&](int id,int x,int top,int w,int h,int opacity){
        put(id,x,top,w,opacity,1,h,true);
    };
    if(foreground){
        // Only the outer edges of the ceilings cross the camera glass.
        if(site==Canal) put(Canopy,232,1522,760,160,1,360,true);
        if(site==Steps) put(Canopy,486,120,-860,173,1,480,true);
        if(site==Choir) put(79,345,1695,-173,185,1,380,true);
        return;
    }
    switch(site) {
    case Canal:
        plane(FarAqueduct,3580,2090,2270,152,.47f);
        plane(68,5940,2510,-1820,120,.67f);
        plane(Aqueduct,3430,2108,1920,217,.88f);
        plane(Aqueduct,6420,3160,-1810,213,1,815);
        plane(Fountain,490,2491,840,242);
        plane(Sluice,6750,2325,650,216);
        plane(Seam,8060,2574,1040,182);
        plane(95,2230,2430,275,202,1,1050);
        plane(94,6070,3208,-230,190,1,765);
        plane(96,6070,3200,280,186);
        pier(107,1930,449,-345,436,213);
        pier(106,1680,1057,319,458,225);
        pier(29,6336,2340,170,790,207);
        plane(67,1190,2496,245,219);
        plane(69,576,2494,-174,220);
        plane(66,7340,2958,302,199);
        break;
    case Steps:
        // Far ribs and masonry barely cross the centre of the open shaft.
        plane(FarAbyss,2920,3650,3070,208,.49f);
        plane(FarAqueduct,2540,3050,-1610,91,.58f,820);
        plane(54,3170,4470,1470,129,.64f);
        plane(55,3720,5075,1150,108,.71f);
        plane(Seam,642,4080,1284,218);
        plane(Escarpment,1235,3392,1850,219,1,1810);
        plane(Escarpment,4548,3376,-1910,219,1,1860);
        plane(Escarpment,4730,4778,-1100,190);
        // The bridges and shelves meet stone or a pair of recessed arches.
        pier(113,2258,3653,1490,1055,226);
        pier(113,3786,3867,-886,925,187);
        pier(110,4065,3714,745,688,211);
        pier(111,4862,3930,-890,1124,236);
        pier(29,2820,1608,163,561,168);
        pier(29,3030,1813,142,555,169);
        pier(113,3450,2009,976,906,196);
        // Bright clusters mark turns and landings. Leave the middle quiet.
        plane(Crystal,2673,1184,-331,229);
        plane(57,3085,1808,180,194);
        plane(Crystal,2301,2448,257,221);
        plane(57,3372,3472,-220,175);
        plane(57,4326,3952,-203,241);
        plane(52,4090,4832,-226,211);
        plane(Seam,5620,5104,-584,217);
        put(16,1110,1370,179,175,1,228,true);
        put(16,3456,3472,-160,151,1,194,true);
        put(16,4530,3962,-205,199,1,258,true);
        put(53,2205,1375,470,223,1,253,true);
        if(!reducedGraphics){
            plane(98,3050,4420,1350,73,.78f);
            plane(103,3050,3160,390,105);
        }
        break;
    case Choir:
        plane(FarTower,1430,2430,-1830,144,.47f);
        plane(Rose,3300,2480,1960,218,.76f);
        plane(ArchiveGallery,4720,2596,1730,210,.9f);
        plane(Masonry,1100,2708,-1290,196,.92f,835);
        plane(Belfry,5557,2188,920,217,.94f);
        pier(29,4374,1943,150,810,214);
        pier(118,6110,1376,514,813,207);
        plane(76,2190,2782,1170,186);
        plane(81,1370,2784,169,241);
        plane(81,4200,2784,-148,232);
        plane(102,1369,2589,35,216);
        plane(102,4200,2616,31,212);
        put(77,2795,1256,293,177,1,429,true);
        put(14,4190,1070,310,157,1,572,true);
        break;
    }
}
