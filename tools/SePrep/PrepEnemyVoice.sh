#!/bin/bash
# audiostock から落とした敵(雑魚・中ボス)のボイスを整えて data/Sound/SE/Voice に置く
# 頭と後ろの無音を切る → 平均の音量をそろえる(はみ出す所はリミッターで -1dB) → 44.1kHz 16bit モノラル WAV
# 使い方: bash PrepEnemyVoice.sh [落としたフォルダ]
SRC="${1:-$HOME/Downloads}"
DST="$(cd "$(dirname "$0")/../.." && pwd)/2026_winter/data/Sound/SE/Voice"
MEAN=-15  # 平均の音量(dB)

TRIM="aformat=channel_layouts=mono,silenceremove=start_periods=1:start_threshold=-45dB,areverse,silenceremove=start_periods=1:start_threshold=-50dB,areverse"

one() { # audiostockの番号 名前 [足すフィルター]
	local filter="$TRIM"
	[ -n "$3" ] && filter="$TRIM,$3"
	local src="$SRC/audiostock_$1.wav"
	[ -f "$src" ] || src="$SRC/audiostock_$1.mp3"
	[ -f "$src" ] || { echo "$2: audiostock_$1 が無いので飛ばす"; return; }
	local mean=$(ffmpeg -hide_banner -i "$src" -af "$filter,volumedetect" -f null - 2>&1 | grep -o "mean_volume: [-0-9.]*" | awk '{print $2}')
	local gain=$(awk "BEGIN{print $MEAN-($mean)}")
	ffmpeg -hide_banner -loglevel error -y -i "$src" -af "$filter,volume=${gain}dB,alimiter=limit=0.89:attack=1:release=30:level=disabled" -ar 44100 -sample_fmt s16 "$DST/$2.wav"
	echo "$2  平均 ${mean}dB → ${gain}dB 足した"
}

one 1078266 EnemyDie0     # ぐわあああ(倒れた)
one 77679   EnemyDie1     # ぐぁー(倒れた)
one 800827  EnemyBlow0    # ぬわぁ！(大きく吹き飛ぶ・腕を斬られる)
one 98666   EnemyFind0    # 敵か！(見つけた)
one 1005451 EnemyFind1    # お前は誰だ(見つけた)
one 800856  EnemyAttack0  # やぁっ(攻撃)
one 98450   EnemyAttack1  # てぁあ！(攻撃)
one 1103206 EnemyDamage0  # うぅ！(軽く斬られた)
one 1137620 EnemyDamage1  # オゥ！(軽く斬られた)

# 中ボス(BossEnemyButcher)
one 844849  ButcherRoar   # ヴオオオーー(戦いの始まり・大技の溜め)
one 1097540 ButcherGrowl  # ゴルルルゥ(跳ぶ叩きつけの溜め)
one 844849  ButcherDie "asetrate=44100*0.8,aresample=44100,afade=t=out:st=1.6:d=0.9,atrim=0:2.5"  # 同じ声を低くして2.5秒で消す(倒れた)
