#!/bin/bash
# PVのサムネイル(1920x1080 の jpg)を作る。配置は thumb/thumb.html
cd "$(dirname "$0")/thumb"
OUT="${1:-/c/Users/$USERNAME/Videos/プロモーション/サムネイル}"; mkdir -p "$OUT"; T="$(mktemp -d)"; W="$(cygpath -m "$T")"
for k in A_夜の街 B_赤と鋼の王 C_ゲーム画面; do
  "/c/Program Files (x86)/Microsoft/Edge/Application/msedge.exe" --headless --disable-gpu --hide-scrollbars --mute-audio --allow-file-access-from-files --user-data-dir="$W/p${k%%_*}" --window-size=1920,1080 --virtual-time-budget=5000 --screenshot="$W/${k%%_*}.png" "file:///$(cygpath -m "$PWD")/thumb.html#${k%%_*}" >/dev/null 2>&1 </dev/null &
done; wait
for k in A_夜の街 B_赤と鋼の王 C_ゲーム画面; do ffmpeg -v error -y -i "$T/${k%%_*}.png" -q:v 2 "$OUT/$k.jpg" </dev/null; done
rm -rf "$T"
