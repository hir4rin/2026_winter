#!/bin/bash
# audiostock から落とした銃兵の SE を整えて data/Sound/SE/Enemy に置く
# 頭と後ろの無音を切る → ピークを -1dB にそろえる → 44.1kHz 16bit WAV
# 使い方: bash PrepGunnerSe.sh [落としたフォルダ] [出力フォルダ]
# 番号は tools/AudiostockSearch/gunner_se.html で決めた物(2027-01-02)
SRC="${1:-$HOME/Downloads}"
DST="${2:-$(cd "$(dirname "$0")/../.." && pwd)/2026_winter/data/Sound/SE/Enemy}"
mkdir -p "$DST"

TRIM="silenceremove=start_periods=1:start_threshold=-50dB,areverse,silenceremove=start_periods=1:start_threshold=-60dB,areverse"

find_src() { # 番号 → ファイル(wav が無ければ mp3)
	[ -f "$SRC/audiostock_$1.wav" ] && { echo "$SRC/audiostock_$1.wav"; return; }
	[ -f "$SRC/audiostock_$1.mp3" ] && echo "$SRC/audiostock_$1.mp3"
}

norm() { # 元 名前 フィルター
	local peak=$(ffmpeg -hide_banner -i "$1" -af "$3,volumedetect" -f null - 2>&1 | grep -o "max_volume: [-0-9.]*" | awk '{print $2}')
	local gain=$(awk "BEGIN{print -1-($peak)}")
	ffmpeg -hide_banner -loglevel error -y -i "$1" -af "$3,volume=${gain}dB" -ar 44100 -sample_fmt s16 "$DST/$2.wav"
	echo "$2  peak ${peak}dB → -1dB"
}

one() { # 番号 名前 [足すフィルター]
	local src="$(find_src $1)"
	[ -n "$src" ] || { echo "$2: audiostock_$1 が無いので飛ばす"; return; }
	norm "$src" "$2" "$TRIM${3:+,$3}"
}

one 1679730 GunShot   "atrim=0:0.42,afade=t=out:st=0.2:d=0.22"   # 撃つ(レーザーガン)//0.3秒おきに鳴るので尾を短く
one 815842  GunLock   "atrim=0:0.25,afade=t=out:st=0.2:d=0.05"   # 狙いが固定された(避ける合図)//固定から発砲まで15F(0.25秒)なので、その前に終わらせる
one 402027  GunReady                                             # 構えて狙い始める
one 310996  GunReload                                            # リロード(ボルトを引いて戻す)//鳴らすフレームは攻撃CSVのseFrame
one 1643803 GunPunch                                             # 銃床打ちの振り
# 弾が壁に当たる音(GunHitWall)は選んでいない。足すならここに one 番号 GunHitWall
