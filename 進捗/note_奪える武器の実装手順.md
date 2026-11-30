# 【C++/DXライブラリ】奪える武器(ガードブレイクで敵の武器を奪って投げる・撃つ)の実装手順

ガードブレイクの切り上げで敵の武器を奪い、空中から投げる・撃つ。
ボスのガトリング(今ある)と、剣兵・バズーカ兵(試作 `[GBSteal]`)を **1つの仕組み** に乗せるための、自分で書くための手順です。

- 設計の図は Artifact「奪える武器の設計」(2026-11-29)。このノートはその「6. 作る手順」を、書きながら学べる形にしたもの。
- コードは**骨組み**です。`TODO` の所を自分で埋める。`なぜ` のコメントは理解用なので、書き終わったら消して短いコメントにしてよい。
- **行番号は書いていません**。書いてある文で検索してください。
- 試作(`[GBSteal]`)は手順8まで残しておく。見比べながら書けるように。

---

## 0. 全体の流れ(先に頭に入れる)

```
[敵]  切り上げ(GuardBreakAttack1)が当たる → OnDamage
        ① CreateStolenWeapon() … 「外れる武器」を作って返す。自分の武器は隠す
        ② player->ReceiveStolenWeapon(武器)
        ③ 自分は「奪われて待つ」ステートへ
[武器] Detach → ToHand(回りながら左手へ) → Held
[プレイヤー] 切り上げのアニメが終わる
        ④ 武器を持っている? → PlayerStateWeaponUse へ
        ⑤ Enter: UseWeaponProfile のアニメ・カメラ
        ⑥ 使うフレームで 武器->Use()   … 投げる / 撃つ
[武器] Used(飛ぶ) → 当たった
        ⑦ 敵->OnStolenWeaponHit(当たり) … 結果は敵が決める(雑魚=即死＋血殺、ボス=300ダメージ)
        ⑧ 雑魚なら player->StartKessatsu(雑魚用の設定)
[プレイヤー] 決めた時間がたつ → Fall。Exit で自分のカメラならふだんへ
[武器] Finished → プレイヤーが手放す
```

### 役割の分け方(ここが設計の芯)

| だれ | すること | しないこと |
|---|---|---|
| 敵 | 武器を作る・自分の武器を隠す・当たったときの結果を決める | プレイヤーのステートを変える |
| 武器(StolenWeapon) | 自分の状態を進める・描く・飛ぶ・当たりを見る | 結果(即死かダメージか)を決める |
| Player | 武器を1本持って Update・Draw を回す・血殺の入口 | 武器の種類で分岐する |
| PlayerStateWeaponUse | UseWeaponProfile どおりにアニメ・使うフレーム・カメラ | 「ボスならこう」と分岐する |

**なぜこう分けるか**: 新しい敵に奪える武器を足すとき、触るのを「その敵」と「その武器」だけにしたいから。
試作はシングルトン(GuardBreakSteal)が `dynamic_cast` で敵の種類を見分けていたので、敵を足すたびに真ん中のクラスを直す必要があった。
「種類ごとの違い」は仮想関数(敵)とデータ(UseWeaponProfile)に押し出し、真ん中(プレイヤーのステート)は分岐しない。

### 進め方

**土台 → ボスを移して前と同じに動くか → 雑魚を足す → 試作を消す**。
ボスを先に移すのは、「今動いているものが同じに動けば土台が正しい」と分かるから。新しい物(雑魚)で土台を試すと、壊れたときにどちらが悪いか分からない。

---

## 手順1(土台): 血殺の入口を1つにする

### 目的
今の `Player::StartSkillKessatsu(pos)` は「スキル用の数字」が中に固定されている。奪った武器の血殺(雑魚用: 40F・0.3×30F・カメラそのまま)も同じ入口から出したいので、**数字を設定(構造体)として外から渡す**形にする。

### なぜ
血殺は「赤い画面の長さ・スロー・カメラ」の組み合わせ。入口が2つあると、片方だけ直して見た目がずれる。
入口を1つにして違いを**データ**にすれば、スキル・奪う・(将来)必殺技が同じ処理を通る。

### 1-1. 構造体を作る(`Character/Player/Player.h` の上のほう、クラスの外)

```cpp
//血殺の出し方
struct KessatsuSetting
{
	int frame = 0;//赤い画面・黒い敵の長さ(BattleManager::SetUltStart に渡す)
	float timeScale = 1.0f;//スローの速さ
	int slowFrame = 0;//スローの長さ(実フレーム)
	bool isChangeCamera = false;//血殺のカメラに切り替えるか
	//TODO: スキルの血殺だけ「技」の記録(AddTechnique)をしている。設定に持たせるか、呼ぶ側でするか決める
};
```

> なぜ構造体か: 引数を4つ並べると、呼ぶ所で「どれが何の数字か」読めなくなる。指定初期化子(`.frame = 40`)で書けば呼ぶ所だけで意味が分かる(`AttackData` と同じ書き方)。

### 1-2. 入口を作る(`Player.h` の `StartSkillKessatsu` の隣に宣言、`.cpp` に中身)

```cpp
void Player::StartKessatsu(const KessatsuSetting& setting, const Vector3& pos)
{
	auto battleMgr = System::GetInstance().GetBattleMgr();
	//TODO: 赤い画面を始める(今の StartSkillKessatsu の1行目を setting.frame で)

	//TODO: トドメのムービー中(GetIsLastHitEventPlaying)ならここで return
	//      なぜ: ムービーが自分でスロー・カメラを決めているので、上書きしないため

	//TODO: スロー(setting.timeScale, setting.slowFrame)

	//TODO: setting.isChangeCamera のときだけ SkillKessatuCamera へ
}
```

### 1-3. 今の入口を「スキル用の設定を渡すだけ」にする

```cpp
void Player::StartSkillKessatsu(const Vector3& pos)
{
	//TODO: kSkillKessatuFrame / kSkillKessatuTimeScaleRate / kSkillKessatuSlowFrame で KessatsuSetting を作る(カメラは切り替える)
	//TODO: 技の記録(AddTechnique)はここに残すか、1-1 の TODO で決めた形に
	//TODO: StartKessatsu(設定, pos)
}
```

> なぜ StartSkillKessatsu を消さないか: 呼んでいる所(`PlayerStateSkillAttack.cpp`、`AttackCol.cpp`)を一度に直さなくて済む。中身だけ入れ替えるので、動きが変わったら原因はこの関数の中だけ。

### 確かめる
スキル1・2・3の血殺が前と同じ(カメラが寄る・スロー・赤い画面の長さ)。

---

## 手順2(土台): 奪った武器の基底とプレイヤーの持ち物

> **進み具合(2026-11-30)**: 2-1〜2-3 は書いた。**次は 2-4 から**。詳しくは `2026_winter/CLAUDE.md` の 11/30。

### 目的
「奪った武器」を1つの基底クラスにする。プレイヤーは**種類を知らずに**持って回せるようにする。敵には「武器を作る」「当たったら結果を決める」の仮想関数を足す。

### 2-1. 使い方のデータ `UseWeaponProfile`(新しいファイル `Character/Player/StolenWeapon/StolenWeapon.h`)

```cpp
//奪った武器をプレイヤーがどう使うか(PlayerStateWeaponUse が読む)
struct UseWeaponProfile
{
	std::string animName;//プレイヤーのアニメ(ComboChain の行から取るなら comboIndex でもよい)
	float animSpeed = 1.0f;
	float startFrame = 0.0f;//アニメを始めるフレーム(RPG7 は 4F から)
	float useFrame = 0.0f;//Use() を呼ぶフレーム
	float endFrame = 0.0f;//このフレームで Fall へ(使い終わってから落ちるまで)
	CameraManager::CameraStateName camera;//このステートの間のカメラ
};
```

> なぜデータにするか: ガトリング(0.3倍・17.2F)、剣(0.5倍・17.2F)、RPG7(0.6倍・14F)の違いは**数字だけ**。数字の違いでステートを分けると、同じ処理のステートが3つできる。

### 2-2. 基底クラス `StolenWeapon`(同じファイル)

```cpp
class EnemyBase;
class Player;

//敵から奪った武器//プレイヤーが持ち、終わったら手放す
class StolenWeapon
{
public:
	enum class Phase
	{
		Detach,//敵の手から外れた瞬間
		ToHand,//回りながら左手へ
		Held,//持っている
		Used,//投げた・撃った後(飛んでいる・当たる)
		Finished,//終わり//プレイヤーが手放す
	};

	StolenWeapon(std::weak_ptr<EnemyBase> owner, std::weak_ptr<Player> player);
	virtual ~StolenWeapon() = default;

	void Update();//Phase で分ける//派生は下の Update〜 を上書き
	virtual void Draw() = 0;

	void Use();//投げる・撃つ//Held / ToHand のときだけ
	void ReturnToOwner();//使う前に終わったとき//敵に返す
	bool IsFinished()const { return m_phase == Phase::Finished; }
	virtual const UseWeaponProfile& GetUseProfile()const = 0;

protected:
	virtual void UpdateToHand();//TODO: 基底で書く(どの武器も同じ「跳ね上がって左手へ」)
	virtual void UpdateHeld() {}
	virtual void OnUse() = 0;//投げる・撃つの中身
	virtual void UpdateUsed() = 0;//飛んでいる間

	std::weak_ptr<EnemyBase> m_owner;//奪われた敵
	std::weak_ptr<Player> m_player;
	Phase m_phase = Phase::Detach;
	float m_frame = 0.0f;//今の Phase の経過(タイムスケールを掛けて進める)
	Vector3 m_pos;
};
```

```cpp
void StolenWeapon::Use()
{
	//TODO: Held / ToHand 以外なら return(2回投げない・返した後に投げない)
	//TODO: OnUse() → m_phase = Used, m_frame = 0
}

void StolenWeapon::ReturnToOwner()
{
	//TODO: 敵に「武器を表示し直して」と伝える(手順6で EnemyBase に足す関数)
	//TODO: m_phase = Finished
	//なぜ: ②〜⑤の間に被弾などでプレイヤーのステートが終わると、武器を使わないまま宙に浮く。敵に返せば元に戻る
}
```

> なぜ Phase を武器が自分で持つか: 「投げたあとプレイヤーが被弾した」とき、ステートは終わっても武器は飛び続けて当たってほしい。
> 状態をステートに置くと、ステートが終わった瞬間に武器も止まる。だから**武器はプレイヤーが持ち、プレイヤーの Update で回す**(ステートの寿命から切り離す)。

> なぜ ToHand を基底で書くか: どの武器も「外れて跳ね上がり、回りながら左手へ」は同じ。試作の `GuardBreakSteal::UpdateWeapon` の ToHand の所、`KingmechGatling::UpdateCut` が参考になる。違うのは持ったときの向き(UpdateHeld・Draw)と使い方(OnUse・UpdateUsed)だけ。

### 2-3. 投げる・撃つの中間クラスは作らない(2026-11-30 決定)

ガトリング・剣・RPG7 は **`StolenWeapon` を直接継承**する。投げる武器(剣・ガトリング)の飛び方は、それぞれのクラスに書く(コピペでよい)。

```cpp
//例: 剣(手順6)
class SwordmanSwordWeapon : public StolenWeapon
{
protected:
	void OnUse()override;//TODO: 投げ始めの位置(手)と行き先(敵の胸)を覚える
	void UpdateUsed()override;//TODO: 回しながら行き先へ。着いたら当たり → m_owner の OnStolenWeaponHit
};
```

> なぜ作らないか:
> - 撃つ武器は RPG7 だけ。派生が1つの中間クラスは、まとめる相手がいない。
> - 剣とガトリングで同じなのは「始めの位置から行き先へ割合で進む」の数行だけ。行き先(胸 / `spine_03`)・回り方(真ん中で縦 / `kSpinAxis`)・届くまでの時間・当たったとき(刺さる / 爆発)は違う。
>   無理に共通にすると、中間クラスに「剣なら」の分岐か、細かい virtual が増えて読みにくくなる。
> - 目安は「3回目でまとめる」。投げる武器が3つになったら(槍・斧の敵など)、3つを見比べて共通の所を中間クラスに抜き出す。

> コピペの注意: 飛び方を直すとき(当たる前に敵が消えたら、など)は**剣とガトリングの両方**を直す。片方に `//SwordmanSwordWeapon::UpdateUsed と同じ形` のように書いておくと気づきやすい。

> 3つの武器のクラスの骨組み(`SwordmanSwordWeapon`・`KingmechGatlingWeapon`・`BazookaRPG7Weapon`)は `Character/Player/StolenWeapon/` に作って登録済み(中身は空。`GetUseProfile` は空の設定を返すだけ)。

### 2-4. プレイヤーの持ち物(`Player.h` / `.cpp`)

```cpp
//Player.h
public:
	void ReceiveStolenWeapon(std::shared_ptr<StolenWeapon> weapon);//敵から渡される
	bool HasStolenWeapon()const;//PlayerStateGuardBreakAttack が見る
private:
	std::shared_ptr<StolenWeapon> m_stolenWeapon;//奪った武器(1本)
```

```cpp
void Player::ReceiveStolenWeapon(std::shared_ptr<StolenWeapon> weapon)
{
	//TODO: もう持っていたら? (前のを ReturnToOwner するか、受け取らないか)
	//TODO: m_stolenWeapon = weapon
}
```

- `Player::Update` の最後のほうで `m_stolenWeapon->Update()`、`IsFinished()` なら `reset()`。
- `Player::Draw` で `m_stolenWeapon->Draw()`。

> なぜ shared_ptr でプレイヤーが持つか: 武器の寿命の持ち主を1人にするため。敵が死んでもプレイヤーのステートが変わっても、武器は自分が終わるまで生きている。
> 敵とプレイヤーは武器を weak_ptr で見ない(持たない)。武器が敵とプレイヤーを weak_ptr で見る。

### 2-5. 敵の仮想関数(`EnemyBase.h`)

```cpp
//奪える武器//切り上げが当たったときに呼ぶ。奪えない敵は nullptr
virtual std::shared_ptr<StolenWeapon> CreateStolenWeapon() { return nullptr; }
//奪われた武器が当たった//結果(即死・ダメージ)は敵が決める
virtual void OnStolenWeaponHit() {}
```

> なぜ標準が nullptr か: 海賊のボスなど奪えない敵は何も書かなくていい(今の打ち上げ→空中コンボのまま)。「書かなければ今まで通り」は、仕組みを足すときの安全な形。

### 確かめる
ビルドが通り、ゲームの動きは何も変わらない(まだ誰も武器を作らない)。

---

## 手順3(土台): 武器を使うステート

### 目的
`PlayerStateBossPartThrow` を元に `PlayerStateWeaponUse` を作る。数字を全部 `UseWeaponProfile` から読む。

### なぜ BossPartThrow を元にするか
「空中で止まる・敵を向く・決めたフレームで投げる・途中で抜けても投げる・自分のカメラなら戻す」は全部すでにある。違うのは「数字がどこから来るか」と「投げる相手が `target->ThrowPart()` か `weapon->Use()` か」だけ。

### 3-1. `Character/Player/State/Attack/PlayerStateWeaponUse.h/.cpp`

```cpp
PlayerStateWeaponUse::PlayerStateWeaponUse(std::weak_ptr<Player> player) : PlayerState(player)
{
	//TODO: player->m_stolenWeapon を weak_ptr で覚える(m_weapon)
	//なぜ weak: 持ち主はプレイヤー。ステートが持つと、ステートが残っている間は武器が消えない
}

void PlayerStateWeaponUse::Enter()
{
	//TODO: 武器が無ければ? (Fall へ。Enter の中で ChangeState してよいか、今のステートの作りを確かめる)
	//TODO: profile = 武器->GetUseProfile()
	//TODO: アニメ(profile.animName, profile.animSpeed, 始めるフレーム)。BossPartThrow の ChangeAnimWithModelHandle を見る
	//TODO: RootMotionCancel::Down(空中で止まったまま)
	//TODO: カメラを profile.camera へ(ChangeStateFromScene)
	//      雑魚用のカメラは敵の位置が要る → 手順5で「敵を渡す」形にする
}

void PlayerStateWeaponUse::Update()
{
	//TODO: 速度0(空中で止まる)
	//TODO: 敵の方を向く(BossPartThrow と同じ)
	//TODO: 使うフレームを越えたら 武器->Use()(1回だけ。m_isUsed)
	//TODO: profile.endFrame を越えたら Fall
	//TODO: m_anim.Update()
}

void PlayerStateWeaponUse::Exit()
{
	//TODO: まだ使っていなければ? → 設計は「使う前に終わったら敵に返す」
	//      ただしボスは今「途中で抜けても投げる」(ボスが待ち続けないように)。どちらに合わせるか決める
	//TODO: 今のカメラの種類が profile のカメラなら PlayerCaemra へ(BossPartThrow の Exit と同じ)
	//なぜ「自分のカメラなら」: Exit の時点で別の演出(血殺のカメラなど)に変わっていたら、それを壊さないため
}

bool PlayerStateWeaponUse::IsInvincible()const { return true; }
```

> 決めること(設計の「まだ決めること」): 投げる・撃つは**自動**か、手に来たあと **Y で押す**か。今は自動。ボタンにするなら Update の「使うフレームを越えたら」の所に入力を足すだけ(押さなければ時間で自動)。

### 3-2. 切り上げの後の分岐(`PlayerStateGuardBreakAttack::UpdateUpAttack`)

今は「ボスのパーツ」と「[GBSteal]」の2つの if がある。これを1つにする。

```cpp
//奪った武器を持っていたら、切り上げの後は自動で使う
if (player->HasStolenWeapon())
{
	//TODO: アニメが終わったら PlayerStateWeaponUse へ
	//TODO: 終わっていなければアニメだけ進めて return(空中コンボへの入力は見ない)
}
```

> この時点ではボスはまだ古い道(`m_bossPartThrowTarget`)を通るので、古い if も**残しておく**。新しい if を上に足すだけ。手順4で古い方を消す。

### 3-3. 空中で落ちないように(`Player.cpp` の IsLeftFloor の落下チェック)
`PlayerStateBossPartThrow` と試作の `PlayerStateGuardBreakSteal` を除外している所に `PlayerStateWeaponUse` も足す。

> なぜ: このステートは空中で止まっている。床から離れたら落下ステートへ、の自動の切り替えに入られると、投げる前に落ちる(試作で一度起きた)。

### 確かめる
ビルドが通る。ボスはまだ古い道なので動きは同じ。

---

## 手順4〜9 の書き方(ヒントは段3まで)

ここから先は、各 TODO に**段3(どのファイルに・どんな名前の関数/変数を・中で何を使うか)**まで書いてある。

| 段 | 中身 | どこにある |
|---|---|---|
| 1 | 参考になる今のコード | 各 TODO の「参考」 |
| 2 | 流れ・考え方 | 各 TODO の箇条書き |
| 3 | 関数・変数の名前と場所、使う関数 | 各 TODO の「足すもの」と箇条書きの中の名前 |
| 4 | 穴あきの擬似コード | Claude に「(項目)のヒント4」と聞く |
| 5 | 完成のコード＋説明 | 〃「ヒント5」→ 読んだら閉じて、見ないで書き直す |

- 名前はおすすめ。変えてもよいが、変えたら後の手順の名前も読み替える。
- 1つの TODO で 10〜15分考えて進まなければ、次の段を聞く。
- 書けたら「なぜこう書いたか」を一言で言えるか確かめる。

---

## 手順4(ボス): ガトリングを新しい仕組みに移す

### 目的
`KingmechGatling` の「切れてから先」(Cut・Hold・Thrown・爆発)を `StolenWeapon` の派生 `KingmechGatlingWeapon` に移す。
**腕に付いている・補給で落ちてくる**(Attached・Supply・Gone)はボスの部品として `KingmechGatling` に残す。

### なぜ分けるか
今の `KingmechGatling` は「ボスの体の一部」と「プレイヤーが投げる物」の2つの仕事を持っている。
奪った後はプレイヤーが持つので、寿命も更新する人も違う。1つのクラスに2つの持ち主がいると、どちらの Update で動いているか追えなくなる。

### 4-1. 切り分けの表

| 今の KingmechGatling | 行き先 |
|---|---|
| Attached・Supply・Gone、ボスのメッシュの表示、補給 | `KingmechGatling` に残す |
| `Cut()` の中身(切れた瞬間の行列) | `KingmechGatlingWeapon` のコンストラクタ |
| `UpdateCut` の前半(跳ね上がり) | 基底の `StolenWeapon::UpdateDetach` |
| `UpdateCut` の後半(手へ寄せる) | 基底の `StolenWeapon::UpdateToHand` |
| `UpdateHold` | 派生の `KingmechGatlingWeapon::UpdateHeld`(回す) |
| `UpdateThrown` / `Explode` | `KingmechGatlingWeapon::OnUse` / `UpdateUsed` |

---

### 4-2. 返されたことを敵に知らせる

**足すもの**
- `EnemyBase.h`(`OnStolenWeaponHit` のすぐ下): `virtual void OnStolenWeaponReturned() {}` ← 中身は空
- `StolenWeapon.cpp` の `ReturnToOwner`: `//	owner->OnStolenWeaponReturned();` のコメントを外す

**気をつけること**
- `StolenWeapon.cpp` に `#include "Character/Enemy/EnemyBase.h"` が要る(無ければ「不完全な型」のエラー)。
- 中身は敵ごとに上書きする(剣兵 6-4、バズーカ兵 7-3)。ボスは 4-6 で「投げる」にするので返ってこない。

**なぜ空か**: 返されて何をするかは敵ごとに違う。基底に書くと奪えない敵まで通る。`CreateStolenWeapon` の標準が `nullptr` なのと同じ。

---

### 4-3. Detach → ToHand → Held に進める(基底)

**参考**: `Character/Enemy/Kingmech/Part/KingmechGatling.cpp` の `UpdateCut`・`UpdateHold`・`GetHandPos`、先頭の定数。

**足すもの(`StolenWeapon.h`)**
```cpp
protected:
	virtual void UpdateDetach();//跳ね上がり//Detach の間
	virtual void UpdateToHand();//(もうある)左手へ寄せる
	virtual void UpdateHeld() {}//(もうある)派生で回すなど

	Vector3 GetHandPos()const;//プレイヤーの左手の位置

	Vector3 m_vel;//跳ね上がりの速度
	Vector3 m_detachPos;//跳ね上がっている本体の位置(ToHand の間も動き続ける。ガトリングの m_cutPos)
```

**`StolenWeapon.cpp` に書くもの**
1. include の下に定数(ガトリングの値をそのまま。名前はどの武器にも使えるように変えた)

   | 新しい名前 | 元の名前(KingmechGatling.cpp) | 値 |
   |---|---|---|
   | `kHandFrameName` | `kHandFrameName` | `"hand_l"` |
   | `kJumpSpeed` | `kCutJumpSpeed` | 25.0f |
   | `kGravity` | `kCutGravity` | 1.2f |
   | `kDetachFrame` | `kPopFrame` | 20.0f |
   | `kToHandFrame` | `kToHandFrame` | 25.0f |

2. **コンストラクタ**: `m_vel` に上向きの `kJumpSpeed` を入れる。
3. **`Update` の switch**: `case Phase::Detach:` で `UpdateDetach()` を呼ぶ。`case Phase::Held:` では先に `m_pos = GetHandPos();`、そのあと `UpdateHeld()`。
4. **`UpdateDetach()`**(参考: `UpdateCut` の「跳ね上がり」の2行)
   - `m_vel.y` を `kGravity × タイムスケール` だけ減らす
   - `m_pos` に `m_vel × タイムスケール` を足す
   - `m_frame >= kDetachFrame` なら `m_detachPos = m_pos;` → `ChangePhase(Phase::ToHand)`
5. **`UpdateToHand()`**(参考: `UpdateCut` の全部。ボスのガトリングと同じく、跳ね上がりを続けながら手へ吸い付く)
   - 跳ね上がりの続き: `m_vel.y` を `kGravity × タイムスケール` だけ減らし、**`m_detachPos`** に `m_vel × タイムスケール` を足す
   - `t = m_frame / kToHandFrame` を `std::clamp` で 0〜1 に(`ChangePhase` で `m_frame` が0に戻るので、`UpdateCut` の `m_frame - kPopFrame` と同じ)
   - `t = t * t * (3 - 2t)`(はじめと終わりをゆっくり)
   - `m_pos = Vector3::Lerp(m_detachPos, GetHandPos(), t)`(動き続ける本体と手の間)
   - `t >= 1` なら `ChangePhase(Phase::Held)`
   - `m_frame += ...` は書かない(`Update` の先頭で足している。`UpdateCut` の1行目は写さない)
6. **`GetHandPos()`**(参考: `KingmechGatling::GetHandPos`)
   - `m_player.lock()`、いなければ `m_pos` を返す
   - `player->GetModelHandle()` に `MV1SearchFrame` で `kHandFrameName` を探し、`MV1GetFramePosition` の位置を返す
7. include: `<algorithm>`(clamp)、`Character/Player/Player.h`、`Main/System.h`(もうある)。

**気をつけること**
- タイムスケールは `System::GetInstance().GetTimeScale()`。`Update` の先頭と同じものを使う。
- ガトリングの「回す角度」は基底に入れない。4-4 で `KingmechGatlingWeapon` に持たせる。
- Detach と ToHand を分けても、ToHand の間も `m_detachPos` を動かすので、動きは `UpdateCut` と同じ(切り上げたらそのまま上へ跳ねて、途中から手へ吸い付く)。Phase を分けておくのは、`Use()` が ToHand から受け付けるため。

**なぜ基底に書くか**: 「敵の手から跳ね上がって左手へ」はどの武器も同じ見せ方にしたい。違うのは数字だけ。

---

### 4-4. `KingmechGatlingWeapon` を作る

**参考**: `KingmechGatling.cpp` のコンストラクタ・`Cut`・`Draw(const MATRIX&)`・`UpdateThrown`・`Explode`・`GetTargetPos`、`PlayerStateBossPartThrow.cpp` の先頭の定数と `Enter`、剣の `SwordmanSwordWeapon.cpp`。

**足すもの(`KingmechGatlingWeapon.h`)**
```cpp
public:
	//cutMat: 切れた瞬間のガトリングの行列(ボスが渡す)
	KingmechGatlingWeapon(std::weak_ptr<EnemyBase> owner, std::weak_ptr<Player> player, const MATRIX& cutMat);
protected:
	void UpdateHeld() override;
private:
	Vector3 GetTargetPos()const;//投げる先(ボスの spine_03)
	MATRIX m_baseRot;//切れた瞬間の向き・大きさ(移動なし)
	float m_spinAngle = 0.0f;//回す角度
	int m_bossTargetFrame = -1;//投げる先のボスの骨
```

**`KingmechGatlingWeapon.cpp` に書くもの**
1. 定数(`KingmechGatling.cpp` から移す): `kSpinAxis`、`kCutSpinSpeed`(0.25)、`kHoldSpinSpeed`(0.5)、`kThrowSpeed`(60)、`kThrowSpinSpeed`(0.7)、`kExplodeDistance`(225)、`kThrowMaxFrame`(90)、`kExplodeEffectScale`(20)、`kBossTargetFrameName`("spine_03")。
2. **コンストラクタ**
   - `m_modelHandle = MV1DuplicateModel(System::GetInstance().GetHandle(AsyncData::KingmechGatlingModel))`
   - `cutMat` の4行目(`m[3][0〜2]`)を `m_pos` に入れ、`m_baseRot` には4行目を0にした `cutMat` を入れる(参考: `Cut` の前半)
   - ボスのモデルに `MV1SearchFrame` で `kBossTargetFrameName` を探して `m_bossTargetFrame` へ。ボスのモデルは `owner.lock()->GetModelHandle()`
3. **`Draw()`**: `Finished` なら return。`MGetRotAxis(kSpinAxis, m_spinAngle)` → `m_baseRot` → `MGetTranslate(m_pos)` の順に `MMult` して `MV1SetMatrix`、`ModelShaderManager::GetInstance().DrawModel(m_modelHandle)`(参考: `Draw(const MATRIX&)`)。
4. **回す角度**: `Detach`・`ToHand` の間は `kCutSpinSpeed`、`Held` は `kHoldSpinSpeed`、`Used` は `kThrowSpinSpeed` を `m_spinAngle` に足す。基底の `UpdateDetach`・`UpdateToHand` を `override` して、`StolenWeapon::UpdateDetach()` を呼んでから角度を足すと書ける。
5. **`OnUse()`**: 何もしなくてよい(経過は `ChangePhase` が0にする)。
6. **`UpdateUsed()`**(参考: `UpdateThrown`・`Explode`)
   - `m_owner.lock()` が無ければ `ChangePhase(Phase::Finished)` して return
   - `toTarget = GetTargetPos() - m_pos`
   - `toTarget.Magnitude() <= kExplodeDistance` か `m_frame >= kThrowMaxFrame` なら:
     `EffectManager::GetInstance().Play(AsyncData::KingmechGatlingExplodeEffect, m_pos, 0.0f, kExplodeEffectScale)` → `owner->OnStolenWeaponHit()` → `ChangePhase(Phase::Finished)` → return
   - それ以外は `m_pos += toTarget.Normalize() * (kThrowSpeed × タイムスケール)`
7. **`GetTargetPos()`**: ボスのモデルの `m_bossTargetFrame` の `MV1GetFramePosition`。
8. **`GetUseProfile()`**: `static const UseWeaponProfile profile = { ... };` で1回だけ作る。
   - `animName`: `ComboIndex::AirAttack5` の行のアニメの名前。`m_comboChain` はプレイヤーの中なので、static の初期化では取れない。**profile に animName を文字列で直接書く**か、**`UseWeaponProfile` に `comboIndex` を足して `PlayerStateWeaponUse::Enter` で `player->m_comboChain[comboIndex].animName` を取る**か、を決める
   - `animSpeed` 0.3f、`startFrame` 0、`useFrame` 17.2f(`kThrowFrame`)、`endFrame` 22.0f(`kEndAnimAttackFrame`)
   - `camera`: `CameraManager::CameraStateName::BossPartThrowCamera`
9. include: `Character/Enemy/EnemyBase.h`、`Main/System.h`、`Render/ModelShaderManager.h`、`Render/EffectManager.h`、`<cmath>`。

**気をつけること**
- `PlayerStateWeaponUse::Enter` は `ChangeAnim`、今の投げ(`PlayerStateBossPartThrow::Enter`)は `ChangeAnimWithModelHandle(player->m_modelHandle, ...)`。プレイヤーは別のモデルのアニメを使っている所があるので、見た目が変なら `ChangeAnimWithModelHandle` に合わせる(`Animation.h` の2つの説明を見る)。
- `PlayerStateWeaponUse::Enter` で `ChangeAnim` の4番目(アニメの最終フレーム)に `m_profile.endFrame` を渡している。今の投げは `node.endFrame`(ComboChain の行の値)を渡している。

---

### 4-5. ボスの側(`BossEnemyKingmech`)

**参考**: `BossEnemyKingmech.cpp` の `CutGatling`・`OnGatlingExploded`、`OnDamage` の「ガードブレイクの切り上げでガトリングを切り落とす」の if。`KingmechGatling::Cut` の前半と `DebugRemove`。

**足すもの**
- `BossEnemyKingmech.h`: `std::shared_ptr<StolenWeapon> CreateStolenWeapon() override;`、`void OnStolenWeaponHit() override;`
- `KingmechGatling.h`: `MATRIX CalcArmMatrix()const;`(腕のガトリングの今の行列)と `void Detach();`(腕から外す)

**`KingmechGatling.cpp` に書くもの**
- `CalcArmMatrix()`: `MMult(MGetTranslate(kArmOffset), MV1GetFrameLocalWorldMatrix(ボスのモデル, m_bossArmFrame))` を返す(`Cut` の1行目と `CalcSupplyMatrix` の1行目と同じ)
- `Detach()`: `Attached` でなければ return。`MV1SetMeshVisible(ボスのモデル, m_bossMeshIndex, FALSE)` → `m_phase = Phase::Gone`(`DebugRemove` と同じ。中身を `Detach` にして `DebugRemove` から呼んでもよい)

**`BossEnemyKingmech::CreateStolenWeapon()`**
1. `m_gatling->GetPhase() != KingmechGatling::Phase::Attached` なら `return nullptr;`
2. `const MATRIX mat = m_gatling->CalcArmMatrix();`(**外す前**に取る)
3. `m_gatling->Detach();`
4. `std::make_shared<KingmechGatlingWeapon>(GetWeakPtr(), m_player, mat)` を返す

**`BossEnemyKingmech::OnStolenWeaponHit()`**: `OnGatlingExploded()` の中身をそのまま移す(`m_isFinisher` なら return、`kGatlingExplodeDamage` を引く、0以下なら `StartFinisher`、`BossPartThrow` なら `OnExploded()`)。

**`OnDamage` の切り上げの所**
1. 条件 `data.comboIndex == ComboIndex::GuardBreakAttack1 && Attached` はそのまま
2. `auto weapon = CreateStolenWeapon();` が `nullptr` でなければ:
   - `CutGatling` の前半(`m_hp` を引く・1残す・`PlayBloodSplash(other)`)
   - `ChangeState(std::make_shared<BossPartThrow>(GetWeakPtr()))`
   - `m_player.lock()` して `player->ReceiveStolenWeapon(weapon)`
   - return

**気をつけること**
- `GetWeakPtr()` の型が `weak_ptr<EnemyBase>` か確かめる(武器のコンストラクタは `weak_ptr<EnemyBase>`)。
- include: `.cpp` に `Character/Player/StolenWeapon/KingmechGatlingWeapon.h`。

**なぜ腕の Gone をすぐにするか**: 補給の判定(`NextAfterIdle` などの「Gone なら補給」)は腕の状態だけを見ている。ボスは投げ返されるまで `BossPartThrow` にいるので、すぐ Gone にしても補給は始まらない。

---

### 4-6. 使う前に終わったら(ボスは投げる・雑魚は返す)

**決めたこと(おすすめ。違うなら変える)**: ボスは投げる、雑魚は返す。違いは**武器の側**に持たせる。

**参考**: `PlayerStateBossPartThrow::Exit`(途中で抜けても投げる)、`BossPartThrow::Update`(600F)。

**変えるもの**
- `StolenWeapon.h`: `void ReturnToOwner();` → `virtual void ReturnToOwner();`
- `KingmechGatlingWeapon.h`: `void ReturnToOwner() override;`
- `KingmechGatlingWeapon::ReturnToOwner()`: 返す代わりに `Use()` を呼ぶ(`Use` の中で `Held`・`ToHand` 以外は何もしないので、Detach のときは `ChangePhase(Phase::Held)` してから `Use()` にするかを決める)
- `PlayerStateWeaponUse::Exit` は今のまま(`ReturnToOwner` を呼ぶだけ)。

**ボスの600F の待ち(`BossPartThrow::Update` の `owner->ThrowPart()`)**
- 案A: `BossEnemyKingmech` に `std::weak_ptr<StolenWeapon> m_stolenGatling;` を足し、`CreateStolenWeapon` で覚える。600F で `lock()` して `Use()`。
- 案B: 600F の if を消す。プレイヤーがどこで抜けても `ReturnToOwner`(=投げる)が呼ばれるなら要らない。4-7 が書けていることが条件。

**なぜ武器の側か**: ステートに「ボスならこう」と書くと、手順0の「真ん中は分岐しない」が崩れる。

---

### 4-7. 切り上げの途中で抜けたとき

**参考**: `PlayerStateGuardBreakAttack::Exit` の `player->m_bossPartThrowTarget.reset();` の行。`Player::ChangeState`(Exit を先に呼ぶ)。

**足すもの**
- `PlayerStateGuardBreakAttack.h`: `bool m_isToWeaponUse = false;`(武器を使うステートへ行くとき true)

**書くもの**
1. `UpdateUpAttack` の `player->ChangeState(std::make_shared<PlayerStateWeaponUse>(m_owner));` の**前**に `m_isToWeaponUse = true;`
2. `Exit` で、`!m_isToWeaponUse && player->HasStolenWeapon()` なら武器を返す。`m_stolenWeapon` は Player の private なので、`Player` に `void ReturnStolenWeapon();`(持っていたら `ReturnToOwner()`)を足して呼ぶ。

**なぜ印を立てるか**: Exit の時点では次のステートが何かを知る方法が無い(`ChangeState` は Exit を呼んでから入れ替える)。

---

### 4-8. 古い道を消す

**消すもの**(それぞれ検索して、使っている所も全部)
- `Player.h` の `RequestBossPartThrow` / `m_bossPartThrowTarget`
- `EnemyBase.h` の `virtual void ThrowPart()`、`BossEnemyKingmech` の `ThrowPart`
- `PlayerStateBossPartThrow.h/.cpp`(vcxproj/filters・Player.h の friend・include)
- `PlayerStateGuardBreakAttack::UpdateUpAttack` の「ボスのパーツを切り落としたら」の if、`Exit` の `m_bossPartThrowTarget.reset()` の行
- `KingmechGatling` の `Phase::Cut / Hold / Thrown`、`Cut` / `Throw` / `UpdateCut` / `UpdateHold` / `UpdateThrown` / `Explode` / `GetHandPos` / `GetTargetPos`、`m_vel` / `m_spinAngle` / `m_cutPos` / `m_bossTargetFrame`、使わなくなった定数
- `BossEnemyKingmech` の `CutGatling` / `OnGatlingExploded`

**残すもの**: `BossPartThrowCamera`、`KingmechGatling` の `Draw(const MATRIX&)`(トドメで使う)・`ResetForFinisher`(`KingmechFinisher.cpp`)・`StartSupply`(`KingmechGatlingSupply.cpp`)・`Vanish`。

**気をつけること**: `KingmechGatling::Draw(const MATRIX&)` の中の「Cut・Hold・Thrown なら描く」の条件も直す(Attached はボスのメッシュで描くので、残るのは Supply だけ)。

### 確かめる
Kingmech のガードブレイク → 切り上げ → ガトリングが切れて左手へ → 投げ返す → 爆発で300ダメージ → 補給、が前と同じ。600F 投げないときも(F2 の Enemy Debug で Stop AI にして試せる)。切り上げの途中で被弾したとき、ボスが膝をついたまま止まらない。

---

## 手順5(土台): 雑魚用のカメラを登録する

### 目的
試作の `GuardBreakStealCamera`(肩越しに見下ろす C3)を `CameraStateName` に登録し、UseWeaponProfile から選べるようにする。

### 5-1. 登録する

**参考**: `BossPartThrowCamera` で検索して出てくる所全部。

**書くもの**
- `Camera/CameraManager.h` の `enum class CameraStateName`: `BossPartThrowCamera,` の下に `StolenWeaponCamera,`
- `CameraManager.cpp` の `ChangeStateFromScene` の switch: `case CameraStateName::StolenWeaponCamera:` で `newState = std::make_shared<GuardBreakStealCamera>(shared_from_this());`
- `CameraManager.cpp` の種類→名前の switch(296行あたり): `case CameraStateBase::Type::GuardBreakStealCamera: return "...";` が無ければ足す
- `CameraManager.cpp` の231行あたり(`type == CameraStateBase::Type::BossPartThrowCamera ||` の並び): 何の判定か読んで、同じ扱いにするなら足す
- クラスの名前を `StolenWeaponCamera` に変えるなら、ファイル名・`CameraStateBase::Type`・vcxproj/filters も

### 5-2. 敵の位置をどこから取るか(案1: プレイヤーの武器から)

**参考**: `GuardBreakStealCamera.cpp` の `UpdateEnemyPos`(試作はシングルトンから)、`BossPartThrowCamera.cpp` の37〜39行(`m_owner.lock()` → `GetContext()->m_player.lock()`)。

**足すもの**
- `Player.h`(public): `std::shared_ptr<StolenWeapon> GetStolenWeapon()const { return m_stolenWeapon; }`

**`UpdateEnemyPos()` に書くもの**
1. `m_owner.lock()` → `GetContext()->m_player.lock()` でプレイヤー
2. `player->GetStolenWeapon()` → `GetOwner()` で敵(学校で足した `StolenWeapon::GetOwner`)
3. 敵がいれば `m_enemyPos = enemy->GetRigidBody().GetPos(); m_hasEnemy = true;`、いなければ `m_hasEnemy = false;`
4. `#include "Battle/GuardBreakSteal.h"` を消して、`Character/Player/StolenWeapon/StolenWeapon.h` と `Character/Enemy/EnemyBase.h` を include

数値は試作のまま(`kUp` 260・`kBack` 220・`kSide` 90・`kTargetToPlayer` 0.3)。

### 確かめる
F2 の Camera Check で切り替えられる(敵がいないときはプレイヤーの向きで見る)。

---

## 手順6(雑魚): 剣兵

### 目的
剣兵の剣を奪って投げ、刺さったら即死＋雑魚用の血殺。剣兵は奪われている間、攻撃してこない。

### 6-1. 剣のモデルを読む

**参考**: `Main/System.cpp` の `kEnemyPartLeftArmModelPath`(定数)と `LoadEnemy` の `case EnemyType::Swordman:`、`Main/System.h` の `EnemyPartLeftArmModel,`。

**書くもの**
- `System.h` の `enum class AsyncData`: `EnemySwordModel,//剣兵の剣(奪って投げる)`
- `System.cpp` の先頭: `const std::string kEnemySwordModelPath = "data/Enemy/Part/Swordman/Sword.mv1";`
- `LoadEnemy` の `case EnemyType::Swordman:` に `LoadStageModel(AsyncData::EnemySwordModel, kEnemySwordModelPath);`
- `System.cpp` の369行あたり(`MV1DeleteModel(m_asyncHandles[...])` の並び)を見て、消す所が要るか確かめる
- `SwordmanSwordWeapon` のコンストラクタで `m_modelHandle = MV1DuplicateModel(System::GetInstance().GetHandle(AsyncData::EnemySwordModel));`

**値**: 原点は握り(Sword_joint)、刃は -Z。回す中心は剣の .cpp の `kSwordCenter`(もう書いてある)。

### 6-2. 外れた瞬間の形と、手に持つ形

**参考**: `Battle/GuardBreakSteal.cpp` の `CalcWeaponMatrix`(剣の Held)と `AxisMatrix`、ガトリングの 4-4 の 2.(行列から位置と向きを分ける)。

**足すもの(`SwordmanSwordWeapon.h`)**
- コンストラクタに `const MATRIX& detachMat`(外れた瞬間の剣の骨の行列)を足す
- `MATRIX m_detachRot;`(外れた瞬間の向き)
- `MATRIX CalcHeldMatrix()const;`(左手に持つ行列)
- `MATRIX AxisMatrix(...)const;`(試作の `GuardBreakSteal::AxisMatrix` をそのまま移す。引数も同じ)

**書くもの**
1. コンストラクタ: `detachMat` の4行目を `m_pos`、4行目を0にしたものを `m_detachRot`
2. `CalcHeldMatrix()`: 試作の `if (m_phase == Phase::Held && player)` の中身。`FramePos` は `MV1GetFramePosition(model, MV1SearchFrame(model, 名前))`。試作の `kSwordTipLocal`・`kSwordScale` の値も移す
3. `Draw()` の else(今は return):
   - `Detach`・`ToHand`: `m_detachRot` × `MGetTranslate(m_pos)`(最初はこれで動かす。持つ向きへだんだん変えるのは後で)
   - `Held`: `CalcHeldMatrix()`

### 6-3. 使い方のデータ

**参考**: `PlayerStateGuardBreakSteal.cpp` の先頭(`kThrowAnimSpeed` 0.5・`kThrowFrame` 17.2)、4-4 の 8.。

**書くもの**: `SwordmanSwordWeapon::GetUseProfile` の profile を埋める。空中弱攻撃5のアニメ(4-4 の 8. で決めた形)、`animSpeed` 0.5f、`useFrame` 17.2f、`endFrame` は試作の当たるまでの時間を見て決める(まず 22.0f)、`camera` は `CameraManager::CameraStateName::StolenWeaponCamera`。

### 6-4. 剣兵の仮想関数(`EnemySwordman`)

**参考**: `GuardBreakSteal::SetEnemyWeaponHidden`(剣を隠す)・`HitEnemy`(血殺の数字)、`EnemyBase.cpp` の `OnDamage` の「体力が0になったときの処理」(死なせ方)、`Player::StartSkillKessatsu(const KessatuSetting&, const Vector3&)`(手順1)。

**足すもの(`EnemySwordman.h`)**
```cpp
	std::shared_ptr<StolenWeapon> CreateStolenWeapon() override;
	void OnStolenWeaponHit() override;
	void OnStolenWeaponReturned() override;
private:
	void SetSwordVisible(bool isVisible);//自分の剣を出す・隠す
```

**書くもの**
- `SetSwordVisible`: `MV1SearchFrame(m_modelHandle, "Paladin_J_Nordstrom.001")` に `MV1SetFrameVisible`。**このモデルはフレームの名前と中身がずれている**(`.001` が剣)。
- `CreateStolenWeapon()`:
  1. 剣の骨の行列 `MV1GetFrameLocalWorldMatrix(m_modelHandle, MV1SearchFrame(m_modelHandle, "mixamorig:Sword_joint"))` を取る(骨の名前は F2 か `tools/EnemySwordExtract` の出力で確かめる)
  2. `SetSwordVisible(false)`
  3. `ChangeState(std::make_shared<EnemyWeaponStolen>(GetWeakPtr()))`(6-5)
  4. `std::make_shared<SwordmanSwordWeapon>(GetWeakPtr(), m_player, 行列)` を返す
- `OnStolenWeaponHit()`:
  1. `m_isLifeZero` などで、もう死んでいたら return
  2. 血殺: `player->StartSkillKessatsu(setting, 胸の位置)`。`KessatuSetting setting{ .frame = 40, .timeScale = 0.3f, .slowFrame = 30, .isChangeCamera = false };`、胸の位置は `m_rb.m_pos + Vector3(0, 100, 0)`
  3. 死なせる: 地上なら `m_hp = 0;` → `ChangeState(std::make_shared<EnemyDie>(GetWeakPtr()))`。空中なら `m_isDieOut = true;` で落ちて着地で死ぬ形(`OnDamage` の `isDropHit` の所)。地上かどうかは `OnDamage` の `isFloor` の取り方を見る
- `OnStolenWeaponReturned()`: `SetSwordVisible(true)` → `ChangeState(NextAfterRecover())`
- 剣が当たったとき: `SwordmanSwordWeapon::UpdateUsed` の `//owner->OnStolenWeaponHit();` のコメントを外す

**気をつけること**: 血殺は**死なせる前**に出す(試作のコメント「敵を黒く・白い血にするため、当てる前に」)。

### 6-5. 奪われている間のステート `EnemyWeaponStolen`(共通)

**参考**: `Character/Enemy/Kingmech/State/BossPartThrow.cpp`(待つステートの形)、`Character/Enemy/State/Defence/EnemyGuardBreak.cpp`(`KnockDownLoop` のアニメの出し方)。

**作るファイル**: `Character/Enemy/State/Hit/EnemyWeaponStolen.h/.cpp`(`EnemyStateBase` 継承)。vcxproj/filters に登録、`EnemyBase.h` に include と `friend class EnemyWeaponStolen;`。

**足すもの**
```cpp
	void Enter() override;
	void Update() override;
	void Exit() override;
	const char* GetName()const override { return "EnemyWeaponStolen"; }
private:
	float m_frame = 0.0f;
```

**書くもの**
- `Enter()`: `owner->m_anim.ChangeAnim(owner->GetAnimName("KnockDownLoop"), true, 0.5f * owner->GetAnimSpeed("KnockDownLoop"));`(見た目A: ガードブレイクのダウンの続き)
- `Update()`:
  - `m_frame += タイムスケール × owner->m_ownTimeScale`
  - 速度を0にしてその場で止まる(`m_rb.m_vel` の XZ を0)
  - `m_frame >= kMaxFrame`(定数、まず 300)なら `owner->OnStolenWeaponReturned()` の代わりに `owner->ChangeState(owner->NextAfterRecover())`(保険)
- 攻撃権: 敵が攻撃権を持ったまま来るか、`ChangeState` で返しているかを `EnemyBase::ChangeState` で確かめる

> ボスの `BossPartThrow` もこれにまとめられるが、まずは雑魚だけで作る。

### 確かめる
トレーニングの部屋で剣兵を割って、試作と同じ流れ(切り上げ → 左手に剣 → 投げる → 刺さって血殺)。割った後、剣兵が攻撃してこない。F3 で剣兵のステートが `EnemyWeaponStolen` になる。

---

## 手順7(雑魚): バズーカ兵

### 目的
RPG7 を肩に担いで5発撃ち、当たったら即死＋雑魚用の血殺。

### 7-1. 弾は `EnemyBazookaMissile` を使い回す

**参考**: `Character/Enemy/Bazooka/EnemyBazookaMissile.cpp`(88行・218行の `.tag = {Collider::Faction::Enemy, ...}`)、`EnemyBazookaMissileCol.cpp` の `OnCollision`、`EnemyBazooka.cpp` の256行(弾を作る所)と `TakeFiredMissiles`、`EnemyManager.cpp` の111行。

**変えるもの**
- `EnemyBazookaMissile.h` のコンストラクタの最後に `Collider::Faction faction = Collider::Faction::Enemy` を足し、`Collider::Faction m_faction;` に覚える
- 88行・218行の `Collider::Faction::Enemy` を `m_faction` に
- `EnemyBazookaMissileCol` にも陣営を渡し(コンストラクタか setter)、`OnCollision` の `other.GetFaction() == Faction::Player` を「自分と反対の陣営」(`m_faction` が Player なら Enemy)に
- `CharacterBase::AttackData` に `bool isStolenWeapon = false;//奪った武器の攻撃` を足し、ミサイルの爆発の攻撃データで `m_faction == Player` のとき true
- `EnemyBase::OnDamage` の最初のほうで `data.isStolenWeapon` なら `OnStolenWeaponHit()` → return

**`BazookaRPG7Weapon` に足すもの**
- `std::vector<std::shared_ptr<EnemyBazookaMissile>> m_missiles;`
- `OnUse()`: 発射位置(試作の `FireBazooka` の `muzzle`)から、ねらう敵の胸へ `std::make_shared<EnemyBazookaMissile>(m_player, muzzle, 胸, Collider::Faction::Player)` を5発
- `UpdateUsed()`: `m_missiles` を全部 Update、終わったものを消す、空になったら `ChangePhase(Phase::Finished)`。ミサイルの終わりの判定は `EnemyManager.cpp` の111行の先で、敵の弾をどう消しているかを見る
- `Draw()`: 担いだ RPG7(7-2)と `m_missiles` の Draw

> 決めること: 5発をまわりの敵にも撃つか(試作は `GuardBreakSteal::PickTargets` で割った敵に3発＋近くの2体に1発ずつ)。撃つなら近くの敵の一覧は `EnemyManager` が要る。血殺は最初の1発目で出す。

### 7-2. 肩に担ぐ

**参考**: `GuardBreakSteal::CalcWeaponMatrix` の「RPG7: +Zが前」から下、`PlayerStateGuardBreakSteal.cpp` の `kBazStartFrame` 4・`kBazAnimSpeed` 0.6・`kBazFireFrame` 14 と42行(`GetAnimName("AirBazookaFire")`)。

**書くもの**
- `BazookaRPG7Weapon` のコンストラクタで `MV1DuplicateModel(System::GetInstance().GetHandle(AsyncData::EnemyBazookaWeaponModel))`
- `MATRIX CalcHeldMatrix()const;`: 試作の RPG7 の Held(`neck_01`・`spine_03`・`hand_l`・`upperarm_l` の位置から作る)。`AxisMatrix` は剣と同じものが要るので、**基底 `StolenWeapon` に移す**とよい
- `GetUseProfile`: `animName` は `"AirBazookaFire"`(ComboChain ではなく `player->GetAnimName` の名前。4-4 の 8. で決めた形に合わせる)、`animSpeed` 0.6f、`startFrame` 4.0f、`useFrame` 14.0f、`camera` は `StolenWeaponCamera`

### 7-3. バズーカ兵の自分の RPG7 を隠す

**参考**: `EnemyBazooka.cpp` の197行 `if (!m_gbStealWeaponHidden) m_weapon->Draw();`。

**書くもの**
- `EnemyBazooka.h`: `bool m_isWeaponStolen = false;`、`CreateStolenWeapon` / `OnStolenWeaponHit` / `OnStolenWeaponReturned` の override
- `CreateStolenWeapon()`: `m_isWeaponStolen = true;` → `EnemyWeaponStolen` へ → `BazookaRPG7Weapon` を作って返す(外れた瞬間の行列は `m_weapon` の行列か、右手の骨の行列)
- `OnStolenWeaponHit()`: 剣兵と同じ(血殺 → 死なせる)。剣兵とまったく同じになるなら、`EnemyBase` に `protected: void DieByStolenWeapon();` を作って両方から呼ぶ
- `OnStolenWeaponReturned()`: `m_isWeaponStolen = false;` → `NextAfterRecover()`
- `Draw` の197行: `m_isWeaponStolen` を見る

### 確かめる
バズーカ兵を割って5発 → 血殺。**敵のミサイルがプレイヤーに当たる今の動きは変わらない**(陣営の標準が Enemy のまま)。

---

## 手順8(片付け): 試作を消す

**消すもの**
1. `[GBSteal]` で検索して全部。試作のファイル: `Battle/GuardBreakSteal.h/.cpp`、`Character/Player/State/Attack/PlayerStateGuardBreakSteal.h/.cpp`(`Camera/CameraState/GuardBreakStealCamera.h/.cpp` は手順5で本番に使っているので残す)。
2. 差し込み: `EnemyBase.h` の `m_gbStealWeaponHidden`・friend、`EnemyBase::OnDamage` の `OnUpperHit`、`PlayerStateGuardBreakAttack` の `GuardBreakSteal::GetInstance().HasTarget()` の if、`Player.h/.cpp`(friend・落下の除外の `PlayerStateGuardBreakSteal`)、`SceneMain`(Init・Update・Draw・デストラクタ)、`EnemyBazooka::Draw`(7-3 で置き換え済み)、`Application.cpp` の `-gbsteal`、vcxproj/filters。
3. **残す**: `ComboChain01.csv` のガードブレイクアタック0 のノックバックY 0(敵を打ち上げない、は仕様)。
4. 自動で確かめる仕組み(`GBSTEAL_AUTO`)が欲しければ、別のデバッグ機能として持ってくる。本番のコードには入れない。

### 確かめる
`[GBSteal]` が0件、Debug・Release のビルドが通る、手順4〜7の確かめをもう一度。

---

## 手順9(素材): 見た目

- 敵の剣のモデル: **済み**(`Sword.mv1`、`tools/EnemySwordExtract/`)。
- 投げた剣の軌跡(試作は白い線と球の仮)、ミサイルの煙と爆発の大きさ、必要なら剣を投げる専用のアニメ(`tools/PlayerAnim/`)。

---

## まだ決めること(どの手順で要るか)

| 決めること | 手順 | メモ |
|---|---|---|
| 使う前に終わったら返すか投げるか | 4-6 | おすすめ: ボスは投げ・雑魚は返す(武器の側の上書きで) |
| ボスの600F の待ち | 4-6 | 案A 武器を覚えておいて使わせる / 案B 消して「抜けたら投げる」に任せる |
| アニメの名前を profile にどう持たせるか | 4-4 | 文字列で直接 / `comboIndex` を足してステートで引く |
| 投げる・撃つは自動かボタンか | 3 | ボタンなら Y、押さなければ時間で自動 |
| 雑魚が奪われている間の見た目 | 6-5 | まずA(ダウンの続き)。B よろけて見上げる / C 武器を探す |
| バズーカでまわりを巻き込むか | 7-1 | |
| 奪えない敵 | 2 | nullptr なら今の打ち上げ→空中コンボのまま |
