#!/bin/bash
# audiostock から落とした UI の WAV を整えて data/Sound/SE/UI に置く
# 頭と後ろの無音を切る → ピークを -1dB にそろえる → 44.1kHz 16bit WAV
# 使い方: bash PrepUiSe.sh [落としたフォルダ]
# 候補と決めた理由は tools/AudiostockSearch/ui_se_list.md
SRC="${1:-$HOME/Downloads}"
DST="$(cd "$(dirname "$0")/../.." && pwd)/2026_winter/data/Sound/SE/UI"
mkdir -p "$DST"

TRIM="silenceremove=start_periods=1:start_threshold=-50dB,areverse,silenceremove=start_periods=1:start_threshold=-60dB,areverse"

# ピークを -1dB にそろえる
norm() { # in out filter
	if [ ! -f "$1" ]; then echo "無い: $(basename "$1" .mp3)"; return; fi
	local peak=$(ffmpeg -hide_banner -i "$1" -af "$3,volumedetect" -f null - 2>&1 | grep -o "max_volume: [-0-9.]*" | awk '{print $2}')
	local gain=$(awk "BEGIN{print -1-($peak)}")
	ffmpeg -hide_banner -loglevel error -y -i "$1" -af "$3,volume=${gain}dB" -ar 44100 -sample_fmt s16 "$2"
	echo "$(basename "$2")  peak ${peak}dB → -1dB"
}

# WAV が無ければ MP3 を使う
one() {
	local in="$SRC/audiostock_$1.wav"
	if [ ! -f "$in" ]; then in="$SRC/audiostock_$1.mp3"; fi
	norm "$in" "$DST/$2.wav" "${3:-$TRIM}"
}

one 52727   Cursor               # カーソル移動(金属的)
one 1235973 Decide               # 重厚感と金属感ある決定音
one 1277611 Cancel               # ライトな感じのキャンセル音
one 1262210 PauseOpen            # メニュー開く・和風
one 1262213 PauseClose           # メニュー閉じる・和風
one 79401   ValueChange          # シュイン！(金属的)
one 126641  Buzzer               # ブブ2(選択不可)
one 88317   ImageSwitch          # シャッ(スワイプ)
one 590047  PageTurn             # 巻物:展開、高速
one 83168   GaugeFull            # キュピン！(ゲージ満タン)
one 1707708 TitleSlash           # 映画風斬撃系 タイトルロゴ
one 1721294 TitlePress "$TRIM,afade=t=out:st=2.0:d=1.0,atrim=0:3.0"   # ガキン(長いので3秒)
one 1459406 ResultBrush "$TRIM,afade=t=out:st=0.8:d=0.4,atrim=0:1.2"  # 筆でサッサッ(長いので最初の一筆)
one 108563  ResultWrite          # シュッと字を書く
one 249535  ResultCount          # カカッ 拍子木
one 1616794 RankDrum             # ドン 和太鼓
one 117638  RankS                # Sランク「ピロピロリーン」
one 1684882 GameOver             # 和風 笛と堤 怪談
# 焚き火は3分あるので、40秒をモノラルにしてループの継ぎ目をなじませる
one 934397  TitleFire "atrim=10:50,asetpts=PTS-STARTPTS,afade=t=in:d=0.5,areverse,afade=t=in:d=0.5,areverse,pan=mono|c0=0.5*c0+0.5*c1"
# 風は後ろ5秒が無音なので、音のある 0.5〜14秒を切ってループの継ぎ目をなじませる
one 54870   TitleWind "atrim=0.5:14.0,asetpts=PTS-STARTPTS,afade=t=in:d=0.6,areverse,afade=t=in:d=0.6,areverse"
