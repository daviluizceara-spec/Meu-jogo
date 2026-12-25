// Reuse the ink seams and premultiplied layers of the approved offline renderer.
#define RIG_ONLY
#include "bake.cpp"
int main() {
    png_image file{};
    file.version = PNG_IMAGE_VERSION;
    assert(png_image_begin_read_from_file(&file, "tools/approved.png"));
    assert(file.width == N && file.height == N);
    file.format = PNG_FORMAT_RGBA;
    vector<unsigned char> raw(N * N * 4);
    assert(png_image_finish_read(&file, nullptr, raw.data(), 0, nullptr));
    Image art(N * N), leg(N * N);
    for (int i = 0; i < N * N; ++i) {
        auto p = &raw[4 * i];
        float a = p[3] > 245 ? 1 : p[3] / 255.f;
        if (p[3] > 2)
            art[i] = {p[0] * a, p[1] * a, p[2] * a, a};
    }
    rig(art);
    auto &body = parts[Body].texture;
    for (int y = 930; y < N; y++)
        for (int x = 520; x < 810; x++) {
            int i = y * N + x;
            float left = 702 + min(0, y - 1020) * .04f;
            float right = 755 + clamp((1040 - y) * .41f, 0.f, 24.f);
            if (y > 1050) {
                left = 699;
                right = y < 1115 ? 764 : 790;
            }
            if (y > 1090)
                left = 693;
            if (x >= left && x <= right)
                leg[i] = body[i];
            if ((x >= left - 2 && x <= right + 2 && y > 975) ||
                (y > 970 && x > max(545.f, 575 - (y - 1023) * .91f) &&
                 x < max(632.f, 656 - (y - 1011) * .53f)))
                body[i] = {};
        }
    FILE *out = fopen("assets/motion.bin", "wb");
    assert(out);
    for (int j = 0; j <= Count; ++j) {
        auto &img = j == Count ? leg : parts[j].texture;
        int l = 320, t = 320, r = 0, b = 0;
        for (int i = 0; i < N * N; i++)
            if (img[i].a > .025f) {
                int x = i % N / 4, y = i / N / 4;
                l = min(l, x);
                t = min(t, y);
                r = max(r, x);
                b = max(b, y);
            }
        int header[] = {l - 1, t - 1, r - l + 3, b - t + 3};
        fwrite(header, 4, 4, out);
        for (int y = t - 1; y <= b + 1; y++)
            for (int x = l - 1; x <= r + 1; x++) {
                Color c;
                for (int dy = 0; dy < 4; dy++)
                    for (int dx = 0; dx < 4; dx++) {
                        int xx = x * 4 + dx, yy = y * 4 + dy;
                        if (xx >= 0 && xx < N && yy >= 0 && yy < N)
                            c = c + img[yy * N + xx];
                    }
                auto byte = [](float v) { return unsigned(v / 16 + .5f); };
                unsigned pixel = byte(c.a * 255) << 24 | byte(c.r) << 16 | byte(c.g) << 8 | byte(c.b);
                fwrite(&pixel, 4, 1, out);
            }
    }
    return fclose(out);
}
