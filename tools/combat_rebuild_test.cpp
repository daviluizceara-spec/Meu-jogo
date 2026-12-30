#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include "../combat_range.h"
#include "../controls.h"
#include <cassert>
#include <cstdio>

using namespace Attacks;

void tick(Combat &c,Motion &m,int count,Input in={}) {
    while (count--) c.step(m,in,Cut::None);
}

struct Sequence {
    CombatRange::Trial trial;
    Combat &c = trial.combat;
    Motion &m = trial.motion;

    explicit Sequence(bool spread=true) {
        if (spread)
            for (auto &target:c.targets) target={-9000,-9000};
        c.lab.stop=0;
    }
    Style strike(Cut input,Input in={}) {
        const unsigned before=c.swingSerial;
        c.step(m,in,input);
        for (int i=0;i<50 && c.swingSerial==before && c.queue;++i) tick(c,m,1);
        assert(c.swingSerial==before+1);
        return c.action.style();
    }
    void approachChain() {
        while (c.action.tick<c.action.timing().chain-6) tick(c,m,1);
    }
};

int main() {
    for (int face : {-1,1}) {
        Sequence s;
        s.m.face=face;
        for (auto style:{Standing,Return,Finish}) {
            s.c.targets[0]={s.m.x+face*174,s.m.y-132};
            if (style!=Standing) s.approachChain();
            assert(s.strike(Cut::Across)==style);
            const auto t=timing[style];
            int active=0;
            for (int k=1;k<=t.last;k++) {
                assert(s.c.action.tick==k);
                active+=s.c.action.active();
                if (k<t.last) tick(s.c,s.m,1);
            }
            assert(active==t.last-t.first+1 && s.c.targets[0].hits==1);
        }
        tick(s.c,s.m,45);
        assert(s.strike(Cut::Across)==Standing);
    }

    {
        Sequence s;
        s.m.powers=0;
        assert(s.strike(Cut::Up)==Standing);
        s.approachChain();
        assert(s.strike(Cut::Across)==Standing);
        tick(s.c,s.m,60);
        Input dodge{};
        dodge.evade=true;
        s.c.step(s.m,dodge,Cut::None);
        assert(!s.c.evading());
        Input hold{};
        hold.attackHeld=true;
        s.strike(Cut::Across,hold);
        tick(s.c,s.m,chargeHold+10,hold);
        tick(s.c,s.m,1);
        assert(s.c.swingSerial==3 && s.c.action.kind==Cut::None);
    }

    for (bool powers:{false,true}) {
        Sequence s;
        if (!powers) s.m.powers=0;
        Input air{};
        air.jump=air.tap=true;
        assert(s.strike(Cut::Across,air)==Aerial);
        assert(!s.m.grounded && s.m.vy<0);
        air.tap=false;
        while(s.c.action.tick<s.c.action.timing().chain-5) tick(s.c,s.m,1,air);
        if (powers) assert(s.strike(Cut::Across,air)==AirReturn);
        else {
            s.c.step(s.m,air,Cut::Across);
            tick(s.c,s.m,inputWindow+1,air);
            assert(s.c.swingSerial==1 && !s.m.grounded);
        }
        tick(s.c,s.m,120);
        assert(s.m.grounded && !s.c.airCombo);
    }

    {
        Sequence s;
        Input hold{};
        hold.attackHeld=true;
        s.strike(Cut::Across,hold);
        tick(s.c,s.m,chargeHold-3,hold);
        tick(s.c,s.m,1);
        assert(s.c.swingSerial==1 && !s.c.queue);
        s.strike(Cut::Across,hold);
        tick(s.c,s.m,chargeHold+2,hold);
        assert(s.c.chargeTicks==chargeHold);
        tick(s.c,s.m,1);
        assert(s.c.action.variant==Charged && s.c.swingSerial==3);
        const auto x=s.m.x;
        Input move{};
        move.axis=.7f;
        tick(s.c,s.m,15,move);
        assert(s.m.x>x+16 && s.c.action.active());
    }

    for (int age : {2,3,6,8,13,14}) {
        Sequence s;
        Input dodge{};
        dodge.evade=true;
        const float x=s.m.x;
        tick(s.c,s.m,1,dodge);
        tick(s.c,s.m,age-1);
        assert(s.c.dodgeAge==age && s.m.x>x+3);
        s.c.defend(s.m,-1);
        const bool avoided=age>=evadeFirst && age<=evadeLast;
        const bool perfect=avoided && age<=perfectLast;
        assert(s.c.life.hp==s.c.life.maximum-!avoided);
        assert(bool(s.c.riposte)==perfect);
        assert(bool(s.c.sounds & Combat::PerfectCue)==perfect);
        if (perfect) {
            // Confirm the input survives hitstop and remains until the dodge cancels.
            assert(s.strike(Cut::Across)==Counter && !s.c.riposte && !s.c.evading());
        }
    }

    {
        Sequence s;
        s.strike(Cut::Across);
        tick(s.c,s.m,8);
        Input dodge{};
        dodge.evade=true;
        tick(s.c,s.m,1,dodge);
        assert(s.c.action.active() && !s.c.evading());
        while (!s.c.evading()) {
            assert(s.c.dodgeQueued);
            tick(s.c,s.m,1);
        }
        assert(s.c.action.kind==Cut::None);
    }

    {
        CombatRange::Trial trial;
        trial.step({},Cut::None,true);
        while (trial.threat<CombatRange::Trial::release-3) trial.step({},Cut::None,false);
        Input dodge{};
        dodge.evade=true;
        dodge.axis=-1;
        trial.step(dodge,Cut::None,false);
        for(int i=0;i<6 && !trial.spent;++i) trial.step({},Cut::None,false);
        assert(trial.combat.riposte && trial.pose.state==HeroAnimation::Dodge && trial.spent);
    }

    LabButtons pad;
    Combat c;
    auto in=pad.route({},LabButtons::Hurt|LabButtons::Attack,&c.lab);
    assert(in.evade && !in.hurt && in.attackHeld && pad.request==Cut::Across);
    in=pad.route({},LabButtons::Hurt|LabButtons::Attack,&c.lab);
    assert(!in.evade && in.attackHeld && pad.request==Cut::None);
    pad.route({},0,&c.lab);
    c.lab.open=true;
    in=pad.route({},LabButtons::Hurt,&c.lab);
    assert(in.hurt && !in.evade);
    puts("Combos in both directions, campaign gates, charge, locomotion, evade boundaries, buffered riposte and training hazard OK");
}
