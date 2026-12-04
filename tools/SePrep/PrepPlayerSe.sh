#!/bin/bash
# audiostock から落とした WAV を整えて data/Sound/SE/Player に置く
# 頭と後ろの無音を切る → ピークを -1dB にそろえる → 44.1kHz 16bit WAV
# 使い方: bash PrepPlayerSe.sh [落としたフォルダ]
SRC="${1:-$HOME/Downloads}"
DST="$(cd "$(dirname "$0")/../.." && pwd)/2026_winter/data/Sound/SE/Player"
mkdir -p "$DST"

TRIM="silenceremove=start_periods=1:start_threshold=-50dB,areverse,silenceremove=start_periods=1:start_threshold=-60dB,areverse"

# ピークを -1dB にそろえる
norm() { # in out filter
	local peak=$(ffmpeg -hide_banner -i "$1" -af "$3,volumedetect" -f null - 2>&1 | grep -o "max_volume: [-0-9.]*" | awk '{print $2}')
	local gain=$(awk "BEGIN{print -1-($peak)}")
	ffmpeg -hide_banner -loglevel error -y -i "$1" -af "$3,volume=${gain}dB" -ar 44100 -sample_fmt s16 "$2"
	echo "$(basename "$2")  peak ${peak}dB → -1dB"
}

one() { norm "$SRC/audiostock_$1.wav" "$DST/$2.wav" "${3:-$TRIM}"; }

one 850661  HitSlash             # 斬撃：武器を突き立てる3(前は 1349970 ザク)
one 1696828 HitBlood             # 斬撃&血飛沫「ザシュ」
one 1737177 KickUp               # 素早く蹴り上げる衣擦れ音
one 1395923 HeavyLanding "$TRIM,afade=t=out:st=1.5:d=1.0,atrim=0:2.5"  # ドオォーン(長いので2.5秒で切る)
one 1738497 ChargeSwing          # 大剣を振り下ろす
one 884848  ChargeWave           # 衝撃波02
one 1735171 Jump                 # 素早く跳び上がる衣擦れ音07
one 52495   Land                 # ジャンプの着地(スタッ)
one 1561378 WallKick             # 地面を蹴ってジャンプ
one 1410662 Die                  # ドシャァ！地面に倒れる
one 85163   Heal                 # ピュルルル…↑(回復)
one 14477   HeartBeat "anull"    # 心臓の鼓動(ループするので切らない)

# 足音(道路を走る)。足音が約0.25秒おきなので、24歩ぶんを切り出してループにする
LOOP="atrim=0.27:6.288,asetpts=PTS-STARTPTS"
norm "$SRC/audiostock_104457.wav" "$DST/Footstep.wav" "$LOOP"
# FastRun 用。音の高さはそのままで1.3倍速
norm "$SRC/audiostock_104457.wav" "$DST/FootstepFast.wav" "$LOOP,atempo=1.3"
