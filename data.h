#pragma once
#include <stdio.h>
#include <string.h>
#ifdef PORTABLE
#include <stdint.h>
#include <stdlib.h>
#define STBI_ONLY_JPEG
#define STBI_SUPPORT_ZLIB
#define STBI_NO_STDIO
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#include "third_party/stb_image.h"

struct Resource {
    const char *path;
    int offset, size, rawSize;
    uint32_t adler;
    bool mapped;
};
#include "windows-data.h"
extern "C" const unsigned char resourceStart[], resourceEnd[];
#ifdef _WIN32
asm(".section .rdata,\"dr\"");
#else
asm(".section .rodata");
#endif
asm(".balign 16\nresourceStart:\n.incbin \"build/windows-data.bin\"\nresourceEnd:\n.text");
#endif

// Decode only the file being read. No temporary files or extra DLLs.
struct Data {
#ifdef PORTABLE
    unsigned char *owned = nullptr;
    const unsigned char *bytes = nullptr;
    size_t left = 0;
    Data(const Data &) = delete;
    Data &operator=(const Data &) = delete;
    ~Data() { free(owned); }
    explicit Data(const char *path) {
        for (const auto &r : gameData) {
            if (strcmp(path, r.path))
                continue;
            size_t end = uintptr_t(resourceEnd) - uintptr_t(resourceStart);
            if (size_t(r.offset) > end || size_t(r.size) > end - r.offset)
                return;
            if (r.mapped) {
                bytes = resourceStart + r.offset;
                left = r.size;
                return;
            }
            owned = (unsigned char *)malloc(r.rawSize);
            if (!owned || stbi_zlib_decode_buffer((char *)owned, r.rawSize,
                           (const char *)resourceStart + r.offset, r.size) != r.rawSize)
                return;
            // stb checks lengths but does not check the Adler-32 trailer.
            uint32_t a = 1, b = 0;
            for (int i = 0; i < r.rawSize; i++) {
                a = (a + owned[i]) % 65521;
                b = (b + a) % 65521;
            }
            if (((b << 16) | a) != r.adler)
                return;
            bytes = owned;
            left = r.rawSize;
            return;
        }
    }
    size_t remaining() const { return left; }
    bool skip(size_t n) {
        if (n > left)
            return false;
        bytes += n;
        left -= n;
        return true;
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
    size_t remaining() const {
        if (!file) return 0;
        long here = ftell(file);
        if (here < 0 || fseek(file, 0, SEEK_END)) return 0;
        long end = ftell(file);
        return fseek(file, here, SEEK_SET) || end < here ? 0 : size_t(end - here);
    }
    bool skip(size_t n) { return file && fseek(file, n, SEEK_CUR) == 0; }
    bool read(void *dst, size_t size) { return file && fread(dst, 1, size, file) == size; }
#endif
};
