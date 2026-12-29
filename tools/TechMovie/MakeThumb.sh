#!/bin/bash
# YouTube のサムネイル(1920x1080 の jpg)を3枚作る。文字・配置は thumb/thumb.html
cd "$(dirname "$0")/thumb"
OUT="../../../進捗/技術解説動画/サムネイル"; T="$(mktemp -d)"; W="$(cygpath -m "$T")"
N=(x 操作感 カメラ バトル設計)
for i in 1 2 3; do
  "/c/Program Files (x86)/Microsoft/Edge/Application/msedge.exe" --headless --disable-gpu --hide-scrollbars --allow-file-access-from-files --user-data-dir="$W/p$i" --window-size=1920,1080 --virtual-time-budget=5000 --screenshot="$W/$i.png" "file:///$(cygpath -m "$PWD")/thumb.html#$i" >/dev/null 2>&1 </dev/null
  ffmpeg -v error -y -i "$T/$i.png" -q:v 2 "$OUT/0${i}_${N[$i]}.jpg" </dev/null
done
rm -rf "$T"
