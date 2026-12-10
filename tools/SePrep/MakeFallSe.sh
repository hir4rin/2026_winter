#!/bin/bash
# 落下中の音(空気を切って落ちていくゴォォ…)をノイズから作って data/Sound/SE/Player/FallRush.wav に置く
# 低いうなり(ブラウンノイズ)＋服がばたつく高い音(ピンクノイズを細かく揺らす)を混ぜ、だんだん強くする
# 使い方: bash MakeFallSe.sh
DST="$(cd "$(dirname "$0")/../.." && pwd)/2026_winter/data/Sound/SE/Player/FallRush.wav"
LEN=3.0       # 長さ(秒)。止めるのはゲーム側(着地・暗転)
RISE=1.2      # 強くなりきるまで(秒)
TMP="$(mktemp -d)"

ffmpeg -hide_banner -loglevel error -y \
	-f lavfi -i "anoisesrc=color=brown:d=$LEN:a=0.9:seed=11" \
	-f lavfi -i "anoisesrc=color=brown:d=$LEN:a=0.9:seed=23" \
	-f lavfi -i "anoisesrc=color=pink:d=$LEN:a=0.6:seed=37" \
	-f lavfi -i "anoisesrc=color=pink:d=$LEN:a=0.6:seed=41" \
	-filter_complex "\
[0]highpass=f=50,lowpass=f=650,lowpass=f=650[l0];\
[1]highpass=f=50,lowpass=f=650,lowpass=f=650[l1];\
[2]bandpass=f=2600:width_type=h:w=2200,tremolo=f=11:d=0.55,volume=0.45[h0];\
[3]bandpass=f=2600:width_type=h:w=2200,tremolo=f=13:d=0.55,volume=0.45[h1];\
[l0][h0]amix=inputs=2:normalize=0[c0];\
[l1][h1]amix=inputs=2:normalize=0[c1];\
[c0][c1]join=inputs=2:channel_layout=stereo,\
volume='min(1\,0.12+0.88*t/$RISE)':eval=frame,\
afade=t=out:st=$(awk "BEGIN{print $LEN-0.3}"):d=0.3[out]" \
	-map "[out]" -ar 44100 -sample_fmt s16 "$TMP/raw.wav"

# ピークを -1dB にそろえる
peak=$(ffmpeg -hide_banner -i "$TMP/raw.wav" -af volumedetect -f null - 2>&1 | grep -o "max_volume: [-0-9.]*" | awk '{print $2}')
gain=$(awk "BEGIN{print -1-($peak)}")
ffmpeg -hide_banner -loglevel error -y -i "$TMP/raw.wav" -af "volume=${gain}dB" -ar 44100 -sample_fmt s16 "$DST"
rm -rf "$TMP"
echo "$(basename "$DST")  peak ${peak}dB → -1dB"
