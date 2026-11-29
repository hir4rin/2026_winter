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

## 手順4(ボス): ガトリングを新しい仕組みに移す

### 目的
`KingmechGatling` の「切れてから先」(Cut・Hold・Thrown・爆発)を `StolenWeapon` の派生 `KingmechGatlingWeapon` に移す。
**腕に付いている・補給で落ちてくる**(Attached・Supply・Gone)はボスの部品として `KingmechGatling` に残す。

### なぜ分けるか
今の `KingmechGatling` は「ボスの体の一部」と「プレイヤーが投げる物」の2つの仕事を持っている。
奪った後はプレイヤーが持つので、寿命も更新する人も違う。1つのクラスに2つの持ち主がいると、どちらの Update で動いているか追えなくなる。

### 4-1. 切り分け

| 今の KingmechGatling | 行き先 |
|---|---|
| Attached・Supply・Gone、ボスのメッシュの表示、補給 | `KingmechGatling` に残す |
| `Cut()` の中身(切れた瞬間の行列・跳ね上がり) | `KingmechGatlingWeapon` のコンストラクタ(Detach) |
| `UpdateCut` / `UpdateHold` | 基底の `UpdateToHand` と派生の `UpdateHeld`(回す) |
| `UpdateThrown` / `Explode` | `KingmechGatlingWeapon::OnUse` / `UpdateUsed`(爆発のエフェクトもここ) |

```cpp
//BossEnemyKingmech
std::shared_ptr<StolenWeapon> BossEnemyKingmech::CreateStolenWeapon()
{
	//TODO: ガトリングが付いていなければ nullptr(補給前に2回目の切り上げ)
	//TODO: 腕のガトリングを消す(KingmechGatling を Gone に。ボスのメッシュを隠す)
	//TODO: 切れた瞬間の行列を渡して KingmechGatlingWeapon を作って返す
}

void BossEnemyKingmech::OnStolenWeaponHit()
{
	//TODO: 今の OnGatlingExploded の中身(300ダメージ、0ならトドメ、待ちのステートに「爆発した」と伝える)
}
```

### 4-2. 渡し方を変える(`BossEnemyKingmech::OnDamage` の CutGatling の所)

```cpp
if (data.comboIndex == ComboIndex::GuardBreakAttack1)
{
	//TODO: auto weapon = CreateStolenWeapon(); nullptr でなければ:
	//TODO:   ダメージ・血(今の CutGatling の前半)
	//TODO:   BossPartThrow へ
	//TODO:   player->ReceiveStolenWeapon(weapon)   ← RequestBossPartThrow の代わり
	//TODO:   return
}
```

> 注意: 今の `CutGatling` は「ダメージ → 切る → ステート → プレイヤーに頼む」の順。`ReceiveStolenWeapon` を先にしても後にしても動くが、**プレイヤーが切り上げのアニメの最後まで武器を持っている**ことが大事(手順3の分岐はアニメの終わりで見る)。

### 4-3. 600F 投げないときの自動の投げ(`BossPartThrow` の待ち)
今は `owner->ThrowPart()` → `m_gatling->Throw()`。新しくはボスがプレイヤーの武器を投げさせる形になるが、**ボスはプレイヤーの武器を知らない**(持っていない)。

- 案A: ボスは「奪われた武器」を weak_ptr で覚えておき、600F で `weapon->Use()`。
- 案B: 600F 待ちをやめ、プレイヤーのステートの Exit で必ず Use() する(今の「途中で抜けても投げる」と同じ)。

> TODO: どちらにするか決める。設計の「使う前に終わったら返す」と、ボスの「待ち続けないように投げる」がここでぶつかる。ボスは投げ、雑魚は返す、にするなら、それは**武器側の違い**(ReturnToOwner を上書きして投げる)にすると、ステートは分岐しないで済む。

### 4-4. 古い道を消す
`RequestBossPartThrow` / `m_bossPartThrowTarget` / `EnemyBase::ThrowPart` / `BossEnemyKingmech::ThrowPart` / `PlayerStateBossPartThrow` / 手順3-2 で残した古い if。
`BossPartThrowCamera` は消さない(UseWeaponProfile のカメラとして使う)。

### 確かめる
Kingmech のガードブレイク → 切り上げ → ガトリングが切れて投げ返す → 爆発で300ダメージ → 補給、が前と同じ。600F 投げないときも(F2 の Enemy Debug で Stop AI にして試せる)。

---

## 手順5(土台): 雑魚用のカメラを登録する

### 目的
試作の `GuardBreakStealCamera`(肩越しに見下ろす C3)を `CameraStateName` に登録し、UseWeaponProfile から選べるようにする。

### 5-1. やること
- `CameraManager.h` の `CameraStateName` に `StolenWeaponCamera`(名前は自由)を足す。
- `CameraManager.cpp` の `ChangeStateFromScene` の switch に case を足す(`BossPartThrowCamera` の case と同じ形)。
- `CameraStateBase::Type` は試作で 33 を足してある。名前を変えるならそこも。

### 5-2. 敵の位置をどこから取るか
試作は `GuardBreakSteal::GetInstance().GetTarget()`(シングルトン)から取っていた。本番ではシングルトンが無い。

```cpp
void StolenWeaponCamera::UpdateEnemyPos()
{
	//TODO: 敵の位置をどこから取る?
	//  案1: プレイヤーの武器から(player->m_stolenWeapon の m_owner)
	//  案2: BossPartThrowCamera と同じように、プレイヤーの向き(GetTargetVec)だけで決める
	//  案3: カメラに SetTarget(weak_ptr<EnemyBase>) を足し、ステートの Enter で渡す
}
```

> なぜ迷うか: `ChangeStateFromScene(名前)` はカメラを**名前だけで**作るので、引数を渡せない。BossPartThrowCamera は Enter で `GetContext()` からプレイヤーを取り、プレイヤーの向きで角度を決めている。
> 案1 は今の仕組みのまま書けて、「武器を持っている間だけのカメラ」なので筋も通る。

数値は試作のまま持ってくる(上260・後ろ220・左90・注視点を敵からプレイヤーへ30%)。

### 確かめる
F2 の Camera Check で切り替えられる(敵がいないときはプレイヤーの向きで見る)。

---

## 手順6(雑魚): 剣兵

### 目的
剣兵の剣を奪って投げ、刺さったら即死＋雑魚用の血殺。剣兵は奪われている間、攻撃してこない。

### 6-1. 剣の武器 `SwordmanSwordWeapon`(`StolenWeapon` 派生)
- モデル: `data/Enemy/Part/Swordman/Sword.mv1`(切り出し済み)。**AsyncData に足して System の `LoadEnemy(Swordman)` で読む**(新しく読むモデルはここに足す決まり)。武器は `MV1DuplicateModel` で複製を持つ。
- 原点は握り(Sword_joint)、刃は -Z。回すときの中心は `VGet(-6.104f, -0.666f, -30.365f)`。
- 外れた瞬間の位置・向き: 敵の `mixamorig:Sword_joint` の行列をそのまま使う(`MV1GetFrameLocalWorldMatrix`)。
  試作は手の位置から始めて向きをいきなり回していた。行列から始めると、敵の手にあった形のまま外れて見える。
- 持つ: 試作の `CalcWeaponMatrix` の Held(左手、前腕の向きに刃を伸ばす)。
- 飛ぶ: 試作の Thrown(9Fで胸へ、回しながら)。**回すときは中心で回す**(試作の `kSwordCenter` の所)。

```cpp
const UseWeaponProfile& SwordmanSwordWeapon::GetUseProfile()const
{
	//TODO: 空中弱攻撃5のアニメ、0.5倍、17.2F で投げる、カメラは手順5のもの
	//      static const で1回だけ作る(毎回作らない)
}
```

### 6-2. 剣兵の仮想関数(`EnemySwordman`)

```cpp
std::shared_ptr<StolenWeapon> EnemySwordman::CreateStolenWeapon()
{
	//TODO: 自分の剣を隠す(MV1SetMeshVisible で Paladin_J_Nordstrom.001 のメッシュ)
	//      なぜ自分で隠す: 試作は外のシングルトンが friend で敵の中を触っていた。隠す・戻すは敵の仕事
	//TODO: 剣の武器を作って返す
}

void EnemySwordman::OnStolenWeaponHit()
{
	//TODO: 即死させる
	//      試作は「下向きに吹き飛ばす攻撃判定」を作っていた(空中だと HP が1残るから)。
	//      本番は結果を敵が決めるので、ここで直接死なせられる(地上なら EnemyDie、空中なら m_isDieOut を立てて落とす)
	//TODO: player->StartKessatsu(雑魚用の設定, 胸の位置)
	//      雑魚用: frame 40 / timeScale 0.3 / slowFrame 30 / isChangeCamera false(試作の K2)
}
```

### 6-3. 奪われている間のステート `EnemyWeaponStolen`(共通・まずは見た目A)

試作では剣兵は奪われた後 Idle に戻り、投げられる前に攻撃してくることがあった。

```cpp
//武器を奪われて待つ//攻撃・ガード・向き直りをしない
void EnemyWeaponStolen::Enter()
{
	//TODO: アニメ(見た目A: ガードブレイクのダウンの続き。キーは敵のアニメCSVの GuardBreak 系)
	//TODO: 攻撃権を持っていたら返す(攻撃の流れの外へ移るので ChangeState が返すはず。確かめる)
}

void EnemyWeaponStolen::Update()
{
	//TODO: その場で止まる
	//TODO: 長すぎたら(武器が戻らない・当たらない)抜ける保険 → NextAfterRecover
}
```

- 返されたとき(`ReturnToOwner` から呼ばれる敵の関数): 武器を表示し直して `NextAfterRecover`。
- `EnemyBase.h` に include と friend、vcxproj/filters に登録。**`GetName()` を必ず実装**(F3 のデバッグ表示)。
- ボスの `BossPartThrow` もこれにまとめられるが、まずは雑魚だけで作る(ボスは膝をつくアニメ・爆発で立ち上がるがあるので、まとめるのは後で)。

### 確かめる
トレーニングの部屋で剣兵を割って、試作と同じ流れ(切り上げ → 左手に剣 → 投げる → 刺さって血殺)。割った後、剣兵が攻撃してこない。

---

## 手順7(雑魚): バズーカ兵

### 目的
RPG7 を肩に担いで5発撃ち、当たったら即死＋雑魚用の血殺。

### 7-1. (`BazookaRPG7Weapon`) 弾は `EnemyBazookaMissile` を使い回す
試作はミサイルのエフェクトを自分で動かしていた(二重の実装)。本番は敵の弾をそのまま使う。

今の `EnemyBazookaMissile` は **陣営が Enemy に固定**(`m_flyCol` の tag、`m_attackCol` の tag、`EnemyBazookaMissileCol::OnCollision` は Player に触れたら爆発)。

```cpp
//TODO: コンストラクタに「だれの弾か」(Collider::Faction)を足す。標準は Enemy(今の敵の弾は変わらない)
//TODO: m_flyCol / m_attackCol の tag をその陣営に
//TODO: EnemyBazookaMissileCol が爆発する相手を「自分と反対の陣営」に
//      なぜ: プレイヤーが撃った弾がプレイヤーに当たって爆発しないように
```

- 撃った弾を誰が更新するか: 敵の弾は `EnemyBazooka::TakeFiredMissiles` で EnemyManager が持つ。奪った武器の弾は **武器が持つ**(武器は弾が全部終わったら Finished)。
- 当たったら `OnStolenWeaponHit`: 爆発の攻撃判定がプレイヤーの陣営になれば、敵の `OnDamage` に来る。`AttackData` に「奪った武器の弾」と分かる印を足し、`OnDamage` から `OnStolenWeaponHit` を呼ぶ形が素直。

> TODO(決めること): 5発をまわりの敵にも撃つか(試作は割った敵＋近くの2体)。撃つなら血殺は「最初の1発目」で出す(試作と同じ)。

### 7-2. 肩に担ぐ
試作の `CalcWeaponMatrix` の RPG7 の Held(肩の上 → 手の上の向き、`tools/PlayerAnim` の bazshot と同じ計算)をそのまま `BazookaRPG7Weapon::Draw` へ。

### 7-3. バズーカ兵の自分の RPG7 を隠す
試作は `m_gbStealWeaponHidden` を外から立てていた。本番は `EnemyBazooka::CreateStolenWeapon` の中で自分のフラグを立て、`Draw` で見る(同じ見た目、持ち主が自分)。

### 確かめる
バズーカ兵を割って5発 → 血殺。**敵のミサイルがプレイヤーに当たる今の動きは変わらない**(陣営の標準が Enemy のまま)。

---

## 手順8(片付け): 試作を消す

- `[GBSteal]` で検索して全部消す。試作のファイル6つ:
  `Battle/GuardBreakSteal.h/.cpp`、`Character/Player/State/Attack/PlayerStateGuardBreakSteal.h/.cpp`、`Camera/CameraState/GuardBreakStealCamera.h/.cpp`(手順5で名前を変えて持ってきたなら、残っている方を確かめる)。
- 差し込み: EnemyBase(OnUpperHit・`m_gbStealWeaponHidden`・friend)、PlayerStateGuardBreakAttack、Player.h/.cpp、SceneMain、EnemyBazooka::Draw、CameraStateBase.h、Application.cpp(`-gbsteal`)。vcxproj/filters。
- **残す**: `ComboChain01.csv` のガードブレイクアタック0 のノックバックY 0(敵を打ち上げない、は仕様)。
- 自動で確かめる仕組み(`GBSTEAL_AUTO`)が欲しければ、別のデバッグ機能として持ってくる。本番のコードには入れない。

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
| 使う前に終わったら返すか投げるか | 3・4 | ボスは投げ(待ち続けないように)、雑魚は返す、なら武器側の上書きで |
| 投げる・撃つは自動かボタンか | 3 | ボタンなら Y、押さなければ時間で自動 |
| カメラが敵の位置をどこから取るか | 5 | 案1(プレイヤーの武器から)が今の仕組みのまま書ける |
| 雑魚が奪われている間の見た目 | 6 | まずA(ダウンの続き)。B よろけて見上げる / C 武器を探す |
| バズーカでまわりを巻き込むか | 7 | |
| 奪えない敵 | 2 | nullptr なら今の打ち上げ→空中コンボのまま |
