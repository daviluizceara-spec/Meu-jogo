OO := $(OO_PS4_TOOLCHAIN)
CXX := clang++
LD := ld.lld
FFMPEG_DIR ?= build/ffmpeg/ps4/install
FLAGS := -I$(FFMPEG_DIR)/include --target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables -std=c++14 -O3 -mtune=btver2 -DPS4 -D_POSIX_C_SOURCE=200809L -isysroot $(OO) -isystem $(OO)/include -isystem $(OO)/include/c++/v1
LIBS := -L$(FFMPEG_DIR)/lib -lavformat -lavcodec -lavutil -lc -lkernel -lc++ -lSceUserService -lSceVideoOut -lSceAudioOut -lScePad -lSceSaveData -lSceSysmodule -lSDL2

eboot.bin: animation_bank.h animation_continuity.hpp vivo_sites.h prologue.h prologue_art.h prologue_data.h assets/prologo.bin encounter.h economy.h economy_data.h assets/lua-npc.bin rope.h rope_art.h corda_data.h corda_visual.h profiling.h fauna.h fauna_art.h vivo.h vivo_data.h vivo_sites.h vivo_motion.h lua_art.h lua_data.h ui_animation.h ui_polish.h $(wildcard third_party/tweeny/*) interativos_data.h interativos.h interativos_art.h console_frame.h vfx.h vfx.cfg passage.h scatter.h grading.h grading.cfg lighting.cfg lighting.h light_config.h interface.h menus.h assets/interface.bin ui/integracao/ui_font.h ui/integracao/hud_layout.h ui/v3/integracao/layout.h npc_data.h assets/npc.bin npc_art.h story.h npc/integracao/npc_animacao.h gallery.h special.h special_art.h relief.h compositions.h pilot_art.h arte/regiao/animacao/ambiente_animacao.h assets/region.bin spring_stream.h room_stream.h third_party/stb_image.h cinema.h video/labels.bin $(FFMPEG_DIR)/lib/libavcodec.a nascente.h calcario.h assets/nascente.bin assets/xisto.bin assets/calcario.bin ldtk/Ruinas-do-Silencio.ldtk third_party/jsmn.h ldtk.h main.cpp motion.h motion_range.h combat_range.h fauna.h fauna_range.h fauna_data.h hero_review.h simulation_clock.h abilities.h progression.h attack.h hero_animation.h actor.h combat_fx.h combat_fx_art.h combat_fx_data.h data.h controls.h room.h combat.h ink.h sound.h audio_world.h audio_mix.h audio_score.h encounter.h vespera.h moth_art.h survival.h hud.h nacar.h nacar_art.h guardian.h guardian_art.h forgotten_data.h scenery.h region.h journal.h journey.h Makefile
	$(CXX) $(FLAGS) -c main.cpp -o travessia.o
	$(LD) travessia.o -o travessia.elf -m elf_x86_64 -pie --script $(OO)/link.x --eh-frame-hdr -L$(OO)/lib $(LIBS) $(OO)/lib/crt1.o
	$(OO)/bin/linux/create-fself -in=travessia.elf -out=travessia.oelf --eboot $@ --paid 0x3800000000000011

assets/nascente.bin assets/xisto.bin assets/calcario.bin &: tools/spring_v2.py arte/nascente_v2/manifesto.json $(wildcard arte/nascente_v2/*/*.png arte/nascente_v2/*/*/*.png) tools/nascente.py tools/calcario.py tools/arte.py docs/10.6/catalogo.csv $(wildcard arte/ruinas/*/*.png)
	python3 -B tools/nascente.py

assets/region.bin: arte/locais-especiais/manifesto.json $(wildcard arte/locais-especiais/assets/*/*.png) arte/expansao-piloto/manifesto.json $(wildcard arte/expansao-piloto/*.png) arte/biomas/manifesto.json arte/biomas/integracao/composicao_salas.json $(wildcard arte/biomas/assets/*/*.png) tools/region_art.py arte/regiao/manifesto.json arte/regiao/composicao.json $(wildcard arte/regiao/*/*.png arte/regiao/*/*/*.png)
	python3 -B tools/region_art.py

npc_data.h assets/npc.bin &: tools/npc.py npc/manifesto.json npc/narrativa/dialogos_pt_BR.json $(wildcard npc/arte/*/*.png npc/arte/*/retratos/*.png)
	python3 -B tools/npc.py

assets/interface.bin: $(wildcard ui/v3/lua/*) tools/interface.py ui/v3/manifesto.json ui/v3/integracao/layout.json $(wildcard ui/v3/arte/*/*.png ui/v3/fontes/*.trf)
	python3 -B tools/interface.py
