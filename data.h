#pragma once
#include <stdio.h>
#include <string.h>
#ifdef PORTABLE
#include "resources.h"
#endif
// One bounded reader for the portable Windows build and ordinary files on other targets.
struct Data {
#ifdef PORTABLE
    const unsigned char *bytes;
    size_t left;
    explicit Data(const char *path) {
        if (!strcmp(path, "assets/motion.bin")) {
            bytes = motionData;
            left = sizeof motionData;
        } else if (!strcmp(path, "assets/nacar.bin")) {
            bytes = nacarData;
            left = sizeof nacarData;
        } else if (!strcmp(path, "assets/hud.bin")) {
            bytes = hudData;
            left = sizeof hudData;
        } else if (!strcmp(path, "assets/vespera.bin")) {
            bytes = vesperaData;
            left = sizeof vesperaData;
        } else if (!strcmp(path, "audio/impact.pcm")) {
            bytes = impactData;
            left = sizeof impactData;
        } else if (!strcmp(path, "audio/whoosh.pcm")) {
            bytes = whooshData;
            left = sizeof whooshData;
        } else {
            bytes = nullptr;
            left = 0;
        }
    }
    bool read(void *dst, size_t size) {
        if (size > left)
            return false;
        memcpy(dst, bytes, size);
        left -= size;
        bytes += size;
        return true;
    }
#else
    FILE *file;
    explicit Data(const char *path) : file(fopen(path, "rb")) {}
    ~Data() {
        if (file)
            fclose(file);
    }
    bool read(void *dst, size_t size) { return file && fread(dst, 1, size, file) == size; }
#endif
};
