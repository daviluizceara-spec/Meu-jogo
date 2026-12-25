OO := $(OO_PS4_TOOLCHAIN)
CXX := clang++
LD := ld.lld
FLAGS := --target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables -std=c++14 -O2 -DPS4 -isysroot $(OO) -isystem $(OO)/include -isystem $(OO)/include/c++/v1
LIBS := -lc -lkernel -lc++ -lSceUserService -lSceVideoOut -lSceAudioOut -lScePad -lSceSysmodule -lSDL2

eboot.bin: main.cpp cycle.h third_party/lz4.c third_party/lz4.h Makefile
	$(CXX) $(FLAGS) -c main.cpp -o idle.o
	$(CXX) $(FLAGS) -c -x c++ third_party/lz4.c -o codec.o
	$(LD) idle.o codec.o -o idle.elf -m elf_x86_64 -pie --script $(OO)/link.x --eh-frame-hdr -L$(OO)/lib $(LIBS) $(OO)/lib/crt1.o
	$(OO)/bin/linux/create-fself -in=idle.elf -out=idle.oelf --eboot $@ --paid 0x3800000000000011
