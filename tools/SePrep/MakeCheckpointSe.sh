#!/bin/bash
# チェックポイントを踏んだ音(仮)を合成して data/Sound/SE/UI/Checkpoint.wav に書き出す
# 本物に替えるときは Checkpoint.wav を上書きするだけ(候補は ../AudiostockSearch/checkpoint_se.html)
# 火がボッと灯る(ノイズ)＋ りん(おりん)の余韻
DST="$(cd "$(dirname "$0")/../.." && pwd)/2026_winter/data/Sound/SE/UI/Checkpoint.wav"
LEN=2.0
TMP="$(mktemp -d)"
# 音の高さの比は りん のような金属の器に寄せる。高い音ほど早く消す。0.06秒遅らせて火の後に鳴らす
RIN="0.50*sin(2*PI*523*t)*exp(-1.8*t)+0.25*sin(2*PI*525.2*t)*exp(-1.8*t)+0.26*sin(2*PI*1443*t)*exp(-3.2*t)+0.12*sin(2*PI*2824*t)*exp(-6*t)+0.05*sin(2*PI*4650*t)*exp(-11*t)"
ffmpeg -hide_banner -loglevel error -y \
	-f lavfi -i "anoisesrc=d=$LEN:c=brown:r=44100:a=0.9:seed=7" \
	-f lavfi -i "anoisesrc=d=$LEN:c=pink:r=44100:a=0.6:seed=11" \
	-f lavfi -i "aevalsrc='($RIN)*min(1,t/0.004)':s=44100:d=$LEN" \
	-filter_complex "
	[0]lowpass=f=420,highpass=f=50,volume='min(1,t/0.03)*exp(-7*t)*3.2':eval=frame[low];
	[1]bandpass=f=1500:w=1800,volume='min(1,t/0.05)*exp(-5*t)*0.9':eval=frame[air];
	[2]adelay=60,volume=0.8[rin];
	[low][air][rin]amix=inputs=3:normalize=0,volume=0.35,atrim=0:$LEN,afade=t=out:st=1.5:d=0.5[mix]" \
	-map "[mix]" -ac 1 -ar 44100 -c:a pcm_f32le "$TMP/raw.wav"
PEAK=$(ffmpeg -hide_banner -i "$TMP/raw.wav" -af volumedetect -f null - 2>&1 | grep -o "max_volume: [-0-9.]*" | awk '{print $2}')
GAIN=$(awk "BEGIN{print -1-($PEAK)}")
ffmpeg -hide_banner -loglevel error -y -i "$TMP/raw.wav" -af "volume=${GAIN}dB,pan=stereo|c0=c0|c1=c0" -sample_fmt s16 "$DST"
rm -rf "$TMP"
echo "Checkpoint.wav peak ${PEAK}dB → -1dB"
