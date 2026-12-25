#!/bin/bash
set -eu -o pipefail
mkdir -p build
${CXX:-g++} -std=c++14 -O3 ${CXXFLAGS:-} tools/combat_demo.cpp ${SDL_LIBS:--lSDL2} -o build/combat
# Render the full simulation once. The final three close-ups reuse those frames.
build/combat render 2>build/combat.log | ffmpeg -v error -y -f rawvideo -pix_fmt bgra -s 1920x1080 -r 60 -i - \
    -c:v libx264 -threads 3 -preset ultrafast -crf 11 -pix_fmt yuv420p build/session.mp4
ffmpeg -v error -y -i build/session.mp4 -f s16le -ar 48000 -ac 2 -i build/combat.pcm -filter_complex '
[0:v]split=4[main][a][b][c];
[1:a]asplit=4[full][s1][s2][s3];
[main]scale=1280:720:flags=lanczos[wide];
[a]trim=start_frame=30:end_frame=62,crop=960:540:212:422,setpts=3*(PTS-STARTPTS),fps=60,scale=1280:720:flags=lanczos[across];
[b]trim=start_frame=147:end_frame=178,crop=960:540:550:410,setpts=3*(PTS-STARTPTS),fps=60,scale=1280:720:flags=lanczos[up];
[c]trim=start_frame=330:end_frame=365,crop=1120:630:430:394,setpts=3*(PTS-STARTPTS),fps=60,scale=1280:720:flags=lanczos[down];
[s1]atrim=start_sample=24000:end_sample=49600,asetpts=PTS-STARTPTS,asetrate=16000,aresample=48000[sa];
[s2]atrim=start_sample=117600:end_sample=142400,asetpts=PTS-STARTPTS,asetrate=16000,aresample=48000[sb];
[s3]atrim=start_sample=264000:end_sample=292000,asetpts=PTS-STARTPTS,asetrate=16000,aresample=48000[sc];
[wide][full][across][sa][up][sb][down][sc]concat=n=4:v=1:a=1[v][audio]' \
    -map '[v]' -map '[audio]' -r 60 -c:v libx264 -threads 3 -preset veryfast -crf 16 -pix_fmt yuv420p \
    -c:a aac -b:a 160k -movflags +faststart build/combate.mp4
