#pragma once

inline void Gallery::landmarks(const Ruins::WorldEvents &events,int vision,int opening){
    if(!local) return;
    switch(local->first){
    case Special::first[Special::Sino]: {
        put(141,3440,912,1520,255,1,928);
        put(140,3440,1124,760);
        put(143,3440,2784,254);
        if(events.count(Special::seen) && !events.count(Special::items[0].claimed))
            put(144,4736,1881,35);
        if(vision){
            const float t=float(Special::duration-vision)/Special::duration;
            const float veil=Motion::ease(t*7)*Motion::ease((1-t)*4);
            put(142,3180+int(t*410),2784,620,int(173*veil));
            const float ring=Motion::ease(1-fabsf(t-.28f)*3.9f)*Motion::ease((1-t)*4);
            put(145,3440,1610,960+int(t*360),int(142*ring));
            put(103,3390+int(t*240),2644,590,int(165*veil));
        }
        break;
    }
    case Special::first[Special::Colosso]:
        // The lower jaw is seated under the shelf. The dark break frames the
        // entrance while the open chamber occupies the rock to its right.
        put(146,4752,3968,1320);
        put(147,4560,3952,630);
        put(148,5352,3952,266);
        if(!events.count(Special::items[1].claimed)) put(149,5184,3883,32);
        if(!events.count(Special::shortcut) || opening)
            put(112,5536,3984-int(62*Motion::ease(1-opening/96.f)),192,
                !events.count(Special::shortcut)?255:opening*255/96,1,53);
        break;
    case Special::first[Special::Peregrinos]: {
        put(150,5456,1456,518);
        put(152,5600,1456,144);
        put(155,5225,1456,114);
        put(151,5480,1456,170);
        put(83,5648,1456,133);
        put(153,5648,1407,110);
        if(!events.count(Special::items[2].claimed)) put(154,5388,1416,25);
        put(102,5252,1318,34,105);
        put(102,5595,1313,44,105);
        put(103,5460,1380,270,59);
        break;
    }
    }
}
