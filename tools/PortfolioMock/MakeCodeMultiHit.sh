#!/bin/bash
# 15枚目のコード画像を Edge のヘッドレスで撮る(2倍の大きさ)
cd "$(dirname "$0")"
D="$(cygpath -m "$PWD")"; O="$D/../../進捗/ポートフォリオ"
EDGE="/c/Program Files (x86)/Microsoft/Edge/Application/msedge.exe"
shot(){ "$EDGE" --headless --disable-gpu --hide-scrollbars --force-device-scale-factor=2 --user-data-dir="$(cygpath -m "${TMPDIR:-/tmp}")/edge_code" --window-size=$3 --screenshot="$O/$2" "file:///$D/code_multihit.html#$1"; }
shot 1 多段コード_普通.png 960,320
shot 2 多段コード_上昇.png 960,245
