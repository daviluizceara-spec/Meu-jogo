#pragma once
#include "data.h"
#include <stdint.h>
#include <stdlib.h>
#ifndef PORTABLE
#define STBI_ONLY_JPEG
#define STBI_SUPPORT_ZLIB
#define STBI_NO_STDIO
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#include "third_party/stb_image.h"
#endif

// The PS4 package stores the NAS2 stream in independently compressed 256 KiB blocks.
// Keep both buffers off the SDL loader thread's stack.
struct SpringStream {
    static constexpr unsigned chunk = 256 * 1024;
    Data source;
    unsigned char *buffer = (unsigned char *)malloc(chunk * 3);
    unsigned cursor = 0, end = 0;
    explicit SpringStream(const char *path) : source(path) {}
    ~SpringStream() { free(buffer); }
    SpringStream(const SpringStream &) = delete;
    SpringStream &operator=(const SpringStream &) = delete;

    bool refill() {
        uint32_t header[3];
        if (!buffer || !source.read(header, sizeof header))
            return false;
        unsigned raw = header[0], packed = header[1];
        if (!raw || raw > chunk || !packed || packed > chunk * 2 ||
            !source.read(buffer + chunk, packed) ||
            stbi_zlib_decode_buffer((char *)buffer, raw, (char *)buffer + chunk, packed) != int(raw))
            return false;
        uint32_t a = 1, b = 0;
        for (unsigned i = 0; i < raw; i++) {
            a = (a + buffer[i]) % 65521;
            b = (b + a) % 65521;
        }
        if (((b << 16) | a) != header[2])
            return false;
        cursor = 0;
        end = raw;
        return true;
    }
    bool skip(size_t length) { return read(nullptr, length); }
    bool read(void *out, size_t length) {
        auto *dst = (unsigned char *)out;
        while (length) {
            if (cursor == end && !refill())
                return false;
            size_t n = end - cursor;
            if (n > length)
                n = length;
            if (dst) { memcpy(dst, buffer + cursor, n); dst += n; }
            cursor += n;
            length -= n;
        }
        return true;
    }
};
