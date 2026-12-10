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
one 18957   ExecutePress         # シャキーン(斬撃音、決定音)(暗殺・確殺で Y を押した瞬間。前は 83171 チャキーン)

# 空中暗殺(PlayerStateAirAssasin)
one 1737050 AirAssasinLeap       # 素早く掴みかかる勢いのある衣擦れ音77(敵へ飛びつく)
one 1657031 AirAssasinGrab       # ドシャァ！勢いよく地面に倒れる(敵に取りつく)
one 643692  AirAssasinKill       # 斬首、剣、素早い恐怖(首を落とす)

# 部位破壊(EnemyBase::OnDamage)
one 326878  PartBreak            # ナイフでグショッと突き刺す

# 必殺技の発動(Player::StartBloodWingActivate。血を吸い込む 0〜40F → 弾ける → 翼)
one 1611507 UltAbsorb            "$TRIM,atrim=start=1.25,asetpts=PTS-STARTPTS,afade=t=in:d=0.08,afade=t=out:st=0.95:d=0.55,atrim=0:1.5"  # エネルギーを吸収する技の音(頭の無音を切った後の1.25秒から。高まりが落ちる所(切った後の0.65秒)を弾ける0.67秒に合わせた)
one 1654872 UltBurst             # [シャキーン・ゴワーン]剣閃・剣戟(闇)(弾ける。翼と同時)

# 血殺・真血殺が当たった音(AttackCol の IsKessatsuHit)
one 1681468 KessatsuHit          # [ジャキーン]刀剣・閃光(剣戟・鋭い)(前は普通のヒットと同じ HitSlash)
one 1587030 UltWing              # 「ばさっ」と傘や翼を広げる音 3(翼が出る)
one 806515  UltChargeAbsorb      "$TRIM,afade=t=out:st=1.35:d=0.45,atrim=0:1.8"  # チャージ、エネルギーが溜まる音(真血殺の溜め。押してから鳴らし、一番大きい所(約1.1〜1.4秒)が本体の一撃(1.33秒)に来る)
one 1235979 UltChargeBlade       "$TRIM,afade=t=out:st=0.55:d=0.3,atrim=0:0.85"  # 剣をかざす音・光る音(真血殺の刀が伸びる。2回鳴るうちの1回目だけ)

one 1554185 PartBrokenStab       # トドメを刺す えぐる(A 突き刺す)
one 131963  PartBrokenDash       # 剣で一閃(B 駆け抜ける)
one 643694  PartBrokenHead       # 斬首・血しぶき(首が飛ぶ A・B)
one 1620463 PartBrokenEndSwing   # 刀を振る音 弱(余韻あり)(B の最後の振り直し。前は 1620449 納刀)

# スキル(弱・強共通)
one 1160530 SkillStart           # 魔法効果のある剣の攻撃音(スキルを出した瞬間)
one 1587691 HitSkill             # 斬撃 ジャキーン 砕け散る技系(スキルのヒット)

# Kingmech のトドメ(KingmechFinisher。曲は止めて SE だけ)
one 825646  FinisherPowerDown "$TRIM,afade=t=out:st=0.6:d=0.6,atrim=0:1.2"  # 機械のパワーダウン 01(膝をつく0.5秒。構えの溜めと重ならないよう1.2秒で消す)
one 191123  FinisherCharge "$TRIM,atrim=start=1.35,asetpts=PTS-STARTPTS"  # 力や気を溜める音 03(構え1.17秒。頭を切って、いちばん高まる所を跳ぶ瞬間に合わせる)
one 1737526 FinisherJump         # 素早く跳躍する衣擦れ音133(跳ぶ)
one 758330  FinisherSplit        # 大彗星の急降下(左右に分かれる。急降下の音はやめた)
one 1653386 FinisherSlash        # 必殺・破壊力抜群の重い一撃#3(斬る。振り始めで鳴らす。前は 1506040 一刀両断)

# 足音(道路を走る)。足音が約0.25秒おきなので、24歩ぶんを切り出してループにする
LOOP="atrim=0.27:6.288,asetpts=PTS-STARTPTS"
norm "$SRC/audiostock_104457.wav" "$DST/Footstep.wav" "$LOOP"
# FastRun 用。音の高さはそのままで1.3倍速
norm "$SRC/audiostock_104457.wav" "$DST/FootstepFast.wav" "$LOOP,atempo=1.3"
