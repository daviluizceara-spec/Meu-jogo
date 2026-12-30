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
        plane(FarAbyss,2870,3380,2720,175,.51f);
        plane(54,1820,4100,-1140,119,.69f);
        plane(55,4310,4770,1410,135,.71f);
        plane(Escarpment,771,1190,1530,230);
        plane(Escarpment,4770,1808,-1430,217,.89f);
        plane(Escarpment,1540,3890,1240,206);
        plane(Seam,520,4076,1420,209);
        pier(110,1235,1616,814,758,238);
        pier(111,4660,1808,-820,906,221);
        pier(110,1270,2850,946,922,208);
        pier(111,4625,3280,-696,1250,219);
        pier(55,3520,3284,933,1190,156);
        plane(Crystal,2480,1190,-405,220);
        plane(Crystal,2670,3278,474,198);
        plane(57,4690,4620,421,214);
        plane(52,452,4078,-214,226);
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
