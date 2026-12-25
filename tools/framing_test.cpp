#include "../room.h"
#include <cassert>
#include <initializer_list>

static unsigned pixels[width * height];
static int silhouette(Actor &actor, float zoom) {
    memset(pixels, 0, sizeof pixels);
    actor.draw(pixels, Motion{}, {}, zoom);
    int low = height, high = 0;
    for (int i = 0; i < width * height; ++i) {
        if (!pixels[i])
            continue;
        int row = i / width;
        if (row < low)
            low = row;
        high = row;
    }
    return high - low + 1;
}

int main() {
    Room scene;
    assert(scene.init("assets/motion.bin"));
    int before = silhouette(scene.actor, 1);
    int after = silhouette(scene.actor, Room::zoom);
    float ratio = float(after) / before;
    assert(before > 250 && ratio >= .6f && ratio <= .7f);
    printf("Idle silhouette at 1080p: %d -> %d px, %.2f%% smaller\n", before, after, 100 * (1 - ratio));
    Combat c;
    c.lab.boxes = c.lab.open = true;
    c.lab.shake = 12;
    Motion m;
    for (int face : {-1, 1}) {
        m.face = face;
        m.x = face > 0 ? room - Motion::half : Motion::half;
        m.cam = face > 0 ? room - width + 148 : -148;
        for (int i = 0; i < 38; ++i) {
            m.camY = i % 2 ? -460 : 0;
            c.action = {Cut::Across, face, i, false};
            c.blade = weapon(m, c.action);
            c.shakeLife = 15 - i % 15;
            scene.draw(pixels, m, &c);
        }
    }
    puts("76 extreme camera frames, max shake, collision overlay and lab OK");
}
