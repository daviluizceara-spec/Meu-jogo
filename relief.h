#pragma once
// Painter's supports only. All walkable lips are drawn separately at the
// LDtk contact line. Recess the back of each arcade so it reads as passable.
inline void Gallery::relief(const Motion &m) {
    using namespace Ruins;
    auto &l=level(site);
    auto back=[&](int id,int x,int top,int span,int depth,int opacity){
        if(sx(x)+abs(view.project(span))/2 < -18 || sx(x)-abs(view.project(span))/2>width+18 ||
           sy(top+depth)<-16 || sy(top)>height+16)return;
        put(id,x,top,span,opacity,1,depth,true);
    };
    // Continuous, room-specific structural spines. Fractures at a change
    // of direction are intentional. Leave the centre of each vista open.
    switch(site){
    case Spring:
        back(109,1954,1324,514,562,161);
        back(107,2656,1488,594,774,148);
        back(106,1724,1864,626,659,152);
        back(68,2124,2050,420,481,140);
        return;
    case Bell:
        back(121,1432,421,774,876,145);
        back(118,1088,1054,741,813,160);
        back(119,2408,1350,910,1076,159);
        back(47,1609,1858,750,516,124);
        break;
    case Bridge:
        back(48,749,417,842,810,161);
        back(48,4512,413,-994,817,173);
        back(47,1520,1166,773,674,155);
        back(47,4250,1166,-785,662,150);
        break;
    case Steps:
        back(110,552,699,870,1039,194);
        back(111,2334,1161,1074,1214,178);
        back(110,631,2319,1100,1126,192);
        back(111,2319,2714,1152,1375,167);
        back(110,1061,3498,1035,1067,147);
        break;
    case Archive:
        back(121,1536,1030,792,1098,127);
        back(118,2414,727,653,894,164);
        back(119,3380,854,649,898,140);
        back(47,3462,1712,908,882,166);
        back(121,4476,1647,799,1142,132);
        break;
    case Canal:
        back(106,1355,928,1162,844,176);
        back(109,2832,1130,1165,993,161);
        back(68,3575,1536,948,742,176);
        back(107,5110,1804,954,884,167);
        break;
    case Garden:
        back(114,930,995,1375,1365,198);
        back(115,3207,666,1366,1434,193);
        back(117,2072,847,1240,1380,164);
        back(116,2255,2109,412,189,192);
        back(114,1860,1902,991,893,169);
        back(115,3059,1882,1145,857,152);
        break;
    case Choir:
        back(125,4429,423,920,1182,147);
        back(118,4058,1454,688,1004,176);
        back(119,5049,1580,1000,836,167);
        back(47,1370,2300,930,334,163);
        break;
    case Vigil:
        back(122,893,1086,805,536,163);
        back(123,2384,1086,810,584,144);
        back(125,3646,425,943,1190,153);
        back(122,4516,1324,846,516,156);
        break;
    case Shrine:
        back(125,1046,1163,683,700,172);
        back(122,540,1378,616,492,162);
        break;
    }
    // The upper and lower transfer ledges must not suggest a closed gate.
    // Find a footing on the next landing or cliff for each offset buttress.
    for(auto b:m.layout()){
        if(!b.ledge || b.y>=l.h-96 || b.y==448 || b.w<112 ||
           sx(b.x+b.w)<-18 || sx(b.x)>width+18 || sy(b.y)>height+18)continue;
        bool left=b.x+b.w/2<l.w/2;
        if(site==Garden)left=b.x<1540|| (b.x>1900&&b.x<2520);
        if(site==Steps)left=b.x<1232;
        int inset=b.w/4;
        int foot=left?b.x+inset:b.x+b.w-inset;
        int floor=l.h;
        for(auto p:m.layout()){
            if(p.y>b.y && p.y<floor && p.x<=foot && p.x+p.w>=foot)floor=p.y;
        }
        int drop=floor-b.y;
        if(drop<96 || sy(floor)<-10)continue;
        int dir=left?1:-1, mid=b.x+b.w/2;
        if(site==Steps){
            // Split schist buttress. The reverse face carries the mineral seam.
            back(left?110:111,mid,b.y-9,b.w+26,clamp(drop+29,206,527),220);
            if(drop>404)put(54,foot,floor+14,dir*clamp(b.w,236,392),179,1,drop+18);
            else if(b.w>369)back(30,foot,b.y+17,dir*134,drop+13,187);
        }else if(site==Garden){
            back(left?114:115,mid,b.y-8,b.w+24,clamp(drop+11,193,530),219);
            back(56,mid,b.y+7,dir*(b.w-10),clamp(drop,149,313),197);
        }else if(site==Canal){
            back(left?106:107,mid,b.y-8,b.w+22,clamp(drop+25,204,604),210);
            if(drop>278)back(9,foot,b.y,154,drop+27,167);
            else back(left?25:26,mid,b.y+12,b.w-6,drop,163);
        }else{
            int stone=site==Choir||site==Vigil||site==Shrine?88:9;
            if(b.w>500 && drop>305){
                back(site==Bridge?47:site==Archive?121:125,mid,b.y-9,b.w+22,drop+33,157);
            }else{
                int w=clamp(b.w*2/5,95,181);
                back(drop>335?stone:29,foot,b.y+4,dir*w,drop+14,drop>700?106:148);
                back(left?25:26,mid,b.y-5,b.w-8,clamp(drop+5,146,310),172);
            }
        }
    }
}
