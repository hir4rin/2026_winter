#!/bin/bash
# タイトル画面を派手にしたサムネイル(1920x1080 の jpg)を作る。中身は thumb/title.html
cd "$(dirname "$0")/thumb"
OUT="${1:-/c/Users/$USERNAME/Videos/プロモーション/サムネイル}"; mkdir -p "$OUT"; T="$(mktemp -d)"; W="$(cygpath -m "$T")"
# 下の端が崩れることがあるので高めに撮って切る
"/c/Program Files (x86)/Microsoft/Edge/Application/msedge.exe" --headless --disable-gpu --hide-scrollbars --mute-audio --allow-file-access-from-files --user-data-dir="$W/p" --window-size=1920,1240 --virtual-time-budget=6000 --screenshot="$W/1.png" "file:///$(cygpath -m "$PWD")/title.html" >/dev/null 2>&1 </dev/null
ffmpeg -v error -y -i "$T/1.png" -vf crop=1920:1080:0:0 -q:v 2 "$OUT/タイトル.jpg" </dev/null
rm -rf "$T"
