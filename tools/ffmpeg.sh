#!/bin/bash
# Run in an empty out-of-tree build directory with FF_SRC pointing to FFmpeg 7.1.1.
set -eu
case "$1" in
windows)
  t=x86_64-w64-mingw32
  opts=(--target-os=mingw32 --cc=$t-clang --ar=$t-ar --ranlib=$t-ranlib --nm=$t-nm --strip=$t-strip --disable-w32threads --extra-cflags=-O2);;
ps4)
  oo=${OO_PS4_TOOLCHAIN:?}
  opts=(--target-os=none --cc="${CC:-clang}" --ar=llvm-ar --ranlib=llvm-ranlib --nm=llvm-nm --disable-asm
    --extra-cflags="--target=x86_64-pc-freebsd12-elf -fPIC -O2 -isysroot $oo -isystem $oo/include"
    --extra-ldflags="--target=x86_64-pc-freebsd12-elf -nostdlib -fuse-ld=lld -L$oo/lib -lc -lkernel");;
*) exit 2;;
esac
"${FF_SRC:?}/configure" --arch=x86_64 --enable-cross-compile "${opts[@]}" --disable-x86asm --disable-everything \
  --disable-avfilter --disable-avdevice --disable-swresample --disable-swscale --disable-programs --disable-doc \
  --disable-network --disable-debug --disable-autodetect --disable-iconv --disable-pthreads --enable-small \
  --enable-decoder=h264,aac --enable-demuxer=mov --disable-symver --prefix="$PWD/install"
if [[ $1 = ps4 ]]; then sed -i "s/^#define HAVE_SYSCTL 1/#define HAVE_SYSCTL 0/" config.h; fi
make -j${JOBS:-3} install
# 7.1.1 references this SEI helper even with HEVC disabled.
make libavcodec/aom_film_grain.o
llvm-ar rcs install/lib/libavcodec.a libavcodec/aom_film_grain.o
