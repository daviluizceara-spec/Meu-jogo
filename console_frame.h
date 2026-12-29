#pragma once
#include <SDL2/SDL.h>
#include <cstdint>
#if defined(__SSE2__)
#include <emmintrin.h>
#endif

// Convert ARGB into the XBGR order expected by VideoOut and the SDL surface.
inline void writeConsoleFrame(void *pixels, int pitch, const unsigned *src, int width, int height,
                              bool writeCombined = false) {
#if defined(__SSE2__)
    const auto red = _mm_set1_epi32(0x00ff0000);
    const auto blue = _mm_set1_epi32(0x000000ff);
    const auto green = _mm_set1_epi32(0x0000ff00);
    const bool stream = writeCombined && !(reinterpret_cast<uintptr_t>(pixels) & 15) && !(pitch & 15);
#endif
    for (int row = 0; row < height; ++row) {
        auto *dst = reinterpret_cast<unsigned *>(static_cast<unsigned char *>(pixels) + size_t(row) * pitch);
        int x = 0;
#if defined(__SSE2__)
        for (; x + 4 <= width; x += 4) {
            auto p = _mm_loadu_si128(reinterpret_cast<const __m128i *>(src + x));
            const auto swapped = _mm_or_si128(_mm_and_si128(p, green),
                _mm_or_si128(_mm_srli_epi32(_mm_and_si128(p, red), 16),
                             _mm_slli_epi32(_mm_and_si128(p, blue), 16)));
            auto *out = reinterpret_cast<__m128i *>(dst + x);
            if (stream) _mm_stream_si128(out, swapped);
            else _mm_storeu_si128(out, swapped);
        }
#endif
        for (; x < width; ++x) {
            const auto p = src[x];
            dst[x] = ((p & 0xff0000) >> 16) | (p & 0xff00) | ((p & 0xff) << 16);
        }
        src += width;
    }
#if defined(__SSE2__)
    if (stream) _mm_sfence();
#endif
}

inline bool copyConsoleFrame(SDL_Surface &screen, const unsigned *pixels, int width, int height) {
    if (screen.format->format != SDL_PIXELFORMAT_BGR888 ||
        screen.w != width || screen.h != height || screen.pitch < width * 4)
        return false;
    if (SDL_LockSurface(&screen) < 0) return false;
    writeConsoleFrame(screen.pixels, screen.pitch, pixels, width, height);
    SDL_UnlockSurface(&screen);
    return true;
}

#ifdef PS4
#include <orbis/libkernel.h>
#include <orbis/VideoOut.h>

class ConsoleVideo {
    static constexpr int count = 3;
    static constexpr size_t alignment = 1024 * 1024;
    int handle = -1, slot = 0;
    int w = 0, h = 0;
    OrbisKernelEqueue queue{};
    bool hasQueue = false, allocated = false;
    off_t physical = 0;
    unsigned char *memory = nullptr;
    size_t stride = 0;
    int64_t serial = 0;

    bool waitPending() {
        // Keep at most one queued flip. The next frame is already in a separate
        // buffer when this waits, so the flip and drawing overlap.
        const uint64_t start = sceKernelGetProcessTime();
        for (;;) {
            const int pending = sceVideoOutIsFlipPending(handle);
            if (pending <= 0) return pending == 0;
            if (sceKernelGetProcessTime() - start >= 250000) return false;
            OrbisKernelUseconds timeout = 40000;
            OrbisKernelEvent event{};
            int events = 0;
            sceKernelWaitEqueue(queue, &event, 1, &events, &timeout);
        }
    }

public:
    ConsoleVideo() = default;
    ConsoleVideo(const ConsoleVideo &) = delete;
    ConsoleVideo &operator=(const ConsoleVideo &) = delete;
    ~ConsoleVideo() { close(); }

    void close() {
        if (handle >= 0) sceVideoOutClose(handle);
        if (hasQueue) sceKernelDeleteEqueue(queue);
        if (memory) sceKernelMunmap(memory, stride * count);
        if (allocated) sceKernelReleaseDirectMemory(physical, stride * count);
        handle = -1;
        memory = nullptr;
        hasQueue = allocated = false;
    }

    bool active() const { return memory != nullptr; }
    bool open(int width, int height) {
        w = width;
        h = height;
        stride = (size_t(w) * h * 4 + alignment - 1) & ~(alignment - 1);
        // Use the same VideoOut bus, pixel format and tiling as the SDL driver.
        handle = sceVideoOutOpen(ORBIS_VIDEO_USER_MAIN, ORBIS_VIDEO_OUT_BUS_MAIN, 0, nullptr);
        if (handle < 0) return false;
        if (!(hasQueue = sceKernelCreateEqueue(&queue, "travessia-video") == 0) ||
            sceVideoOutAddFlipEvent(queue, handle, nullptr) < 0 ||
            !(allocated = sceKernelAllocateDirectMemory(0, ORBIS_KERNEL_MAIN_DMEM_SIZE, stride * count,
                                                       alignment, ORBIS_KERNEL_WC_GARLIC, &physical) == 0)) {
            close();
            return false;
        }
        void *mapping = nullptr;
        if (sceKernelMapDirectMemory(&mapping, stride * count,
                                     ORBIS_KERNEL_PROT_CPU_RW | ORBIS_KERNEL_PROT_GPU_RW, 0,
                                     physical, alignment) < 0) {
            close();
            return false;
        }
        memory = static_cast<unsigned char *>(mapping);
        void *addresses[count];
        for (int i = 0; i < count; ++i) addresses[i] = memory + stride * i;
        OrbisVideoOutBufferAttribute attribute{};
        sceVideoOutSetBufferAttribute(&attribute, ORBIS_VIDEO_OUT_PIXEL_FORMAT_A8B8G8R8_SRGB,
                                       ORBIS_VIDEO_OUT_TILING_MODE_LINEAR, ORBIS_VIDEO_OUT_ASPECT_RATIO_16_9,
                                       w, h, w);
        if (sceVideoOutRegisterBuffers(handle, 0, addresses, count, &attribute) < 0 ||
            sceVideoOutSetFlipRate(handle, ORBIS_VIDEO_OUT_FLIP_60HZ) < 0) {
            close();
            return false;
        }
        slot = 0;
        serial = 0;
        return true;
    }

    bool present(const unsigned *pixels) {
        writeConsoleFrame(memory + stride * slot, w * 4, pixels, w, h, true);
        if (!waitPending() ||
            sceVideoOutSubmitFlip(handle, slot, ORBIS_VIDEO_OUT_FLIP_VSYNC, ++serial) < 0)
            return false;
        slot = (slot + 1) % count;
        return true;
    }
};
#endif
