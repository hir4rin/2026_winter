#!/bin/bash
# audiostock から落とした WAV を整えて data/Sound/SE/Boss に置く
# 頭と後ろの無音を切る → ピークを -1dB にそろえる → 44.1kHz 16bit WAV
# 使い方: bash PrepBossSe.sh [落としたフォルダ]
SRC="${1:-$HOME/Downloads}"
DST="$(cd "$(dirname "$0")/../.." && pwd)/2026_winter/data/Sound/SE/Boss"
mkdir -p "$DST"

TRIM="silenceremove=start_periods=1:start_threshold=-50dB,areverse,silenceremove=start_periods=1:start_threshold=-60dB,areverse"

# ピークを -1dB にそろえる
norm() { # in out filter
	[ -f "$1" ] || { echo "$(basename "$2"): $(basename "$1") が無いので飛ばす"; return; }
	local peak=$(ffmpeg -hide_banner -i "$1" -af "$3,volumedetect" -f null - 2>&1 | grep -o "max_volume: [-0-9.]*" | awk '{print $2}')
	local gain=$(awk "BEGIN{print -1-($peak)}")
	ffmpeg -hide_banner -loglevel error -y -i "$1" -af "$3,volume=${gain}dB" -ar 44100 -sample_fmt s16 "$2"
	echo "$(basename "$2")  peak ${peak}dB → -1dB"
}

# 元は wav か mp3(無ければ飛ばす)
one() {
	local src="$SRC/audiostock_$1.wav"
	[ -f "$src" ] || src="$SRC/audiostock_$1.mp3"
	[ -f "$src" ] || { echo "$2: audiostock_$1 が無いので飛ばす"; return; }
	norm "$src" "$DST/$2.wav" "${3:-$TRIM}"
}


# ボス Kingmech(候補は tools/AudiostockSearch/boss_se.html)
one 1398811 BossBoot             # 巨大ロボット 軋み キュイーン(登場 目が光る)
one 1094381 BossRoar             # 怪獣の鳴き声・咆哮(登場の咆哮・技6)
one 115442  BossStep             # 巨大ロボットの足音(まだ鳴らしていない)
one 1644087 BossSwing            # ブオン！重くうなる風切り音(技0 横なぎ)
one 1298585 BossStomp            "$TRIM,afade=t=out:st=2.0:d=0.8,atrim=0:2.8"  # 怪獣の大きな足音 2(技2 踏みつけ)
one 1476027 BossPunch            # 叩き落し ダガーン(技3 地面パンチ)
one 322221  BossDash             # スーパーロボ加速時のスラスター音(技4 走り出し)
one 955311  BossMissileLaunch    # ミサイル発射音A01
one 119884  BossMissileWarn      # コックピットの電子音_04(予告の円)
one 42262   BossMissileFall      # ヒューン〜ドンのヒューン(落ちてくる)
one 60305   BossExplode          # ボーン(着弾音)(ミサイルの着弾)
one 60620   BossGatlingSupply    # ウィーンガチャ(ガトリングが付く)
one 1212731 BossGatlingExplode   # 金属的な響きを持つ、爆発・破壊音(投げ返したガトリングの爆発)
