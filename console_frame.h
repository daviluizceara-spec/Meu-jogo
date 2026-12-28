#pragma once
#include <SDL2/SDL.h>
#if defined(__SSE2__)
#include <emmintrin.h>
#endif

// The OpenOrbis window surface is XBGR8888. Convert the CPU scene
// directly into its existing SDL surface, respecting the row pitch.
inline bool copyConsoleFrame(SDL_Surface &screen,const unsigned *pixels,int width,int height){
    if(screen.format->format!=SDL_PIXELFORMAT_BGR888 ||
       screen.w!=width || screen.h!=height || screen.pitch<width*4)
        return false;
    if(SDL_LockSurface(&screen)<0)return false;
    for(int row=0;row<height;row++){
        const auto *src=pixels+size_t(row)*width;
        auto *dst=reinterpret_cast<unsigned*>(static_cast<unsigned char*>(screen.pixels)+size_t(row)*screen.pitch);
        int x=0;
#if defined(__SSE2__)
        const auto red=_mm_set1_epi32(0x00ff0000);
        const auto blue=_mm_set1_epi32(0x000000ff);
        const auto green=_mm_set1_epi32(0x0000ff00);
        for(;x+4<=width;x+=4){
            auto p=_mm_loadu_si128(reinterpret_cast<const __m128i*>(src+x));
            const auto swapped=_mm_or_si128(_mm_and_si128(p,green),
                _mm_or_si128(_mm_srli_epi32(_mm_and_si128(p,red),16),
                             _mm_slli_epi32(_mm_and_si128(p,blue),16)));
            _mm_storeu_si128(reinterpret_cast<__m128i*>(dst+x),swapped);
        }
#endif
        for(;x<width;x++){
            const auto p=src[x];
            dst[x]=((p&0xff0000)>>16)|(p&0xff00)|((p&0xff)<<16);
        }
    }
    SDL_UnlockSurface(&screen);
    return true;
}
