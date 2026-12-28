#!/bin/bash
# csv_figure_small.html を Edge で撮って 進捗/ポートフォリオ/攻撃CSVの図_小.png に出す(背景は透明)
cd "$(dirname "$0")"
"/c/Program Files (x86)/Microsoft/Edge/Application/msedge.exe" --headless=new --disable-gpu --hide-scrollbars --default-background-color=00000000 --force-device-scale-factor=3 --window-size=688,522 --user-data-dir="$(cygpath -w "${TMPDIR:-/tmp}")\\edge_csvfig" --screenshot="$(cygpath -w ../../進捗/ポートフォリオ)\\攻撃CSVの図_小.png" "file:///$(cygpath -m "$PWD")/csv_figure_small.html"
