// Write unscaled frames before subtitles for byte comparison with ffmpeg -pix_fmt bgra.
#define SDL_MAIN_HANDLED
#include "../cinema.h"
int main(int, char **) {
    FilmTrack video;
    if (!video.open(AVMEDIA_TYPE_VIDEO))
        return 1;
    static unsigned pixels[width * height];
    int index = 0;
    const int times[] = {1, 4, 8, 13, 20, 26, 31, 34};
    while (video.next()) {
        for (int t : times) {
            if (index != t * 24)
                continue;
            if (!video.rgb(pixels))
                return 2;
            char name[64];
            snprintf(name, sizeof name, "frame-%d.bgra", t);
            FILE *out = fopen(name, "wb");
            if (!out || fwrite(pixels, sizeof pixels, 1, out) != 1 || fclose(out))
                return 3;
        }
        ++index;
    }
    return index == 842 ? 0 : 4;
}
