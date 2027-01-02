#!/bin/bash
set -eu
export DOTNET_SYSTEM_GLOBALIZATION_INVARIANT=1
bin="$OO_PS4_TOOLCHAIN/bin/linux"
id=MOVE02601
cid=IV0000-${id}_00-MOVEMENTTEST0001
sfo=sce_sys/param.sfo
mkdir -p sce_sys/about sce_module
sample="$OO_PS4_TOOLCHAIN/samples/SDL2"
for asset in sce_sys/about/right.sprx sce_module/libSceFios2.prx sce_module/libc.prx; do
    test -f "$asset" || cp "$sample/$asset" "$asset"
done
pkg="$bin/PkgTool.Core"
"$pkg" sfo_new "$sfo"
entry(){ "$pkg" sfo_setentry "$sfo" "$1" --type "$2" --maxsize "$3" --value "$4"; }
entry APP_TYPE Integer 4 1
entry APP_VER Utf8 8 01.70
entry ATTRIBUTE Integer 4 0
entry CATEGORY Utf8 4 gd
entry CONTENT_ID Utf8 48 "$cid"
entry DOWNLOAD_DATA_SIZE Integer 4 0
entry SYSTEM_VER Integer 4 0
entry TITLE Utf8 128 "Travessia"
entry TITLE_ID Utf8 12 "$id"
entry VERSION Utf8 8 01.70
"${HOST_CXX:-g++}" -std=c++14 -O2 tools/ps4_terrain.cpp -o ./bake_terrain
./bake_terrain
python3 tools/interface.py --console
test -s assets/forgotten-score.pcm && test -s assets/forgotten-water.wav || python3 tools/forgotten-assets.py
python3 tools/ps4_spring.py
python3 tools/stream-assets.py
python3 -B tools/interativos.py
python3 tools/audio-bank.py
shopt -s nullglob
tracks=(audio/runtime/*.wav audio/runtime/score.pcm audio/runtime/vozes.txt audio/nascente/efeitos/*.wav audio/vozes/*.wav)
panoramas=(assets/regions/*.jpg)
ambience=(assets/vivo/*.wav)
test -s audio/runtime/score.pcm && test -s audio/runtime/agua.wav && test -s audio/runtime/caverna.wav
"$bin/create-gp4" -out pkg.gp4 --content-id="$cid" --files "eboot.bin sce_sys/about/right.sprx sce_sys/param.sfo sce_sys/icon0.png sce_module/libSceFios2.prx sce_module/libc.prx video/Abertura_final.mp4 video/Abertura_Prologo.mp4 assets/prologo.bin assets/anim-enemies.bin assets/anim-guard.bin assets/anim-fauna.bin assets/motion.bin assets/vivo-art.bin assets/corda.bin ${ambience[*]} assets/lua-art.bin assets/lua-fauna.bin assets/fauna-sfx.bin assets/lua-combat.bin assets/combat-sfx.bin assets/interface.zbin assets/lua-guardian.bin assets/forgotten-sfx.bin assets/forgotten-water.wav assets/forgotten-score.pcm assets/calcario.bin assets/xisto.bin assets/nascente.zbin assets/terrain.bin assets/lua-interactive.bin assets/region.bin assets/lua-npc.bin assets/spring-props.bin ${panoramas[*]} audio/impact.pcm audio/whoosh.pcm audio.cfg ${tracks[*]}"
# create-gp4 only lists audio beneath assets. Register the top-level folder as well.
sed -i '/<rootdir>/a\        <dir targ_name="video" /><dir targ_name="audio"><dir targ_name="nascente"><dir targ_name="efeitos" /></dir><dir targ_name="runtime" /><dir targ_name="vozes" /></dir>' pkg.gp4
sed -i '/<dir targ_name="assets"/a\        <dir targ_name="vivo" />' pkg.gp4
if (( ${#panoramas[@]} )); then sed -i '/<dir targ_name="assets"/a\        <dir targ_name="regions" />' pkg.gp4; fi
"$pkg" pkg_build pkg.gp4 .
"$pkg" pkg_validate "$cid.pkg"
