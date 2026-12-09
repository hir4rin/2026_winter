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

# 確殺(PlayerStatePartBrokenKill)
one 1620460 PartBrokenReady      # 刀・剣を強く構える音(入った瞬間 A・B)
one 1554185 PartBrokenStab       # トドメを刺す えぐる(A 突き刺す)
one 131963  PartBrokenDash       # 剣で一閃(B 駆け抜ける)
one 643694  PartBrokenHead       # 斬首・血しぶき(首が飛ぶ A・B)
one 1620463 PartBrokenEndSwing   # 刀を振る音 弱(余韻あり)(B の最後の振り直し。前は 1620449 納刀)

# スキル(弱・強共通)
one 1160530 SkillStart           # 魔法効果のある剣の攻撃音(スキルを出した瞬間)
one 1587691 HitSkill             # 斬撃 ジャキーン 砕け散る技系(スキルのヒット)

# 足音(道路を走る)。足音が約0.25秒おきなので、24歩ぶんを切り出してループにする
LOOP="atrim=0.27:6.288,asetpts=PTS-STARTPTS"
norm "$SRC/audiostock_104457.wav" "$DST/Footstep.wav" "$LOOP"
# FastRun 用。音の高さはそのままで1.3倍速
norm "$SRC/audiostock_104457.wav" "$DST/FootstepFast.wav" "$LOOP,atempo=1.3"
