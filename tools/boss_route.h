#pragma once
// Only sends normal player commands. The simulation owns all timing, damage and movement.
inline Input bossRoute(const Combat &c, const Motion &m, Cut &cut) {
    const auto &b = c.boss;
    using G = Guardian;
    Input cmd{};
    float d = b.x - m.x, dist = fabsf(d), dir = d > 0 ? 1 : -1;
    if(b.waiting){cmd.axis=1;return cmd;}
    if (b.locked())
        return cmd;
    bool tell = b.state == G::Tell, strike = b.state == G::Strike;
    float target = b.x - dir * 190;
    if (b.state == G::Fracture)
        target = b.x - dir * 480;
    if (tell || strike) {
        if (b.move == G::Spires || b.move == G::Area) {
            float s = b.lock > b.x ? 1 : -1;
            target = b.lock + s * (b.move==G::Area?318:188);
        }
        if (b.move == G::Vault) {
            target = b.dest + (b.dest > b.from ? 1 : -1) * 260;
            cmd.jump = strike && b.age >= 39 && b.age < 100;
        }
        if (b.move == G::Reap || b.move == G::Rush) {
            cmd.jump = (tell ? b.attackClip().active - b.age < 30 : b.age < 43);
            if (b.move == G::Rush)
                target = b.dest - b.face * 228;
            else
                target = b.from + b.face * 347;
        }
    }
    if (b.state == G::Rest && b.age < 76 && dist < 255 && c.action.kind == Cut::None && !c.queue && !m.stun) {
        cut = Cut::Across;
        cmd.axis = .4f * dir;
    } else
        cmd.axis = limit((target - m.x - m.vx * .045f) / 65, -1, 1);
    return cmd;
}
