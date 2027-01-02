# 銃兵の射撃のしくみ

2027-01-02 に作った、銃兵(`EnemyGunner`)が「狙う → 3連射 → リロード」で撃つ処理のまとめです。
上から順に読むと、1発の弾がどう生まれて消えるかを追えるように書いています。最後に、理解の確認用の問題があります。

## 1. 先に結論

新しい「射撃ステート」は作っていません。**前からある攻撃の流れに、銃兵だけの答えを差し込んだ**だけです。

- 流れ(いつ何をするか) … 今までのステートと CSV が決める
- 中身(何を撃つか・どこを狙うか) … `EnemyGunner` が決める
- 弾の一生 … `EnemyBullet` が持ち、`EnemyManager` が動かす

## 2. 登場するもの

| もの | 役目 | 新しい? |
|---|---|---|
| `EnemyGunnerAttack.csv` | 攻撃の順番・長さ・射程・威力 | 行を足した |
| `EnemyAttackPre` / `EnemyAttack` / `EnemyAttackEnd` | 予備動作・攻撃・後隙 | 前からある |
| `EnemyGunner` | 撃つかどうか・狙う向き・弾を作る | 関数を足した |
| `EnemyGunnerWeapon` | 銃のモデル。銃口の位置を答え、銃を狙う向きへ回す | 関数を足した |
| `EnemyAimLine` | 照準線を描く | 新しい |
| `EnemyBullet` | 弾。まっすぐ飛んで、当たるか射程を過ぎたら終わる | 新しい |
| `EnemyBulletCol` | 弾の攻撃判定(`AttackCol` の子) | 新しい |
| `SoftLine3D` | ふちがぼけた光の線を描く道具 | 新しい |
| `AttackTokenManager` | 攻撃権。射撃の枠(1体)を足した | 種類を足した |
| `EnemyManager` | 弾を受け取って、動かして、描く | 関数を足した |

## 3. 1回の射撃を時間で追う

ゲームのコピーで測った、9m離れて立っているプレイヤーへの1回分です。1秒は60フレーム(F)です。

| 経過 | ステート | 起きること |
|---|---|---|
| 0F | `EnemyAttackPre` #1 | 攻撃権(射撃)を取る。細い線がプレイヤーを追う |
| 46F | 同じ | **向きが固定される**。線が太く明るくなる |
| 60F | `EnemyAttack` #1 | 1発目。線は細く戻る |
| 78F | `EnemyAttack` #2 | 2発目 |
| 96F | `EnemyAttack` #3 | 3発目 |
| 114F | `EnemyAttack` #4 | リロード(99F)。線は消える |
| 214F | `EnemyCaution` | 攻撃権を返して横歩き(120F) |
| 336F | `EnemyAttackPre` #1 | 次の射撃 |

`#` の番号は `m_currentAttackIndex`、つまり CSV の index です。
避けるための時間は、固定されてから1発目までの約14Fと、弾が届くまでの約13F(9mのとき)です。

## 4. 流れ：CSV で4つの攻撃をつなぐ

| index | 名前 | 予備動作 | アニメ | attackRange | nextAttack |
|---|---|---|---|---|---|
| 0 | 銃床打ち | 45F | `Rifle Punch` | 250 | -1 |
| 1 | 射撃1発目 | **60F(45Fまで追う)** | `Gunplay (1)` | 1200 | **2** |
| 2 | 射撃2発目 | 無し | `Gunplay (1)` | 0 | **3** |
| 3 | 射撃3発目 | 無し | `Gunplay (1)` | 0 | **4** |
| 4 | リロード | 無し | `Reloading` | 0 | -1 |

つないでいるのは `EnemyBase::NextAfterAttackEnd()` です。`nextAttack` が0以上なら、予備動作を飛ばして次の `EnemyAttack` へ行きます。

```cpp
const int next = GetAttackNode(m_currentAttackIndex).nextAttack;
if (next >= 0)
{
	m_currentAttackIndex = next;
	return std::make_shared<EnemyAttack>(GetWeakPtr(), true);//true = 連撃の続き
}
```

2〜4の射程が0なのは、「リロードだけを急に出す」ようなことを防ぐためです。攻撃を選ぶときは、射程が0の行を選びません。

**なぜ CSV か**: 狙う長さや弾の数は、遊びながら何度も変える値だからです。F8 で読み直せるので、ビルドせずに試せます。弾を5発にしたいときは、行を足して `nextAttack` をつなぎ、`EnemyGunner.cpp` の先頭にある index の定数を合わせます。

## 5. 撃つかどうかを決める：`SelectAttackIndex`

```cpp
if (m_attackCoolTime > 0.0f)return -1;
//…プレイヤーとの距離を測る
if (distance <= 銃床打ちの射程)return kPunchIndex;//近い → 殴る
if (!m_status.canShoot)return -1;                 //撃たない設定
if (m_isSightBlocked)return -1;                   //壁に向かって撃たない
if (distance <= 射撃の射程)return kShootFirstIndex;
return -1;                                        //-1 = 今は攻撃しない
```

`EnemyBase` の元の関数は「射程に入っている攻撃からランダムに選ぶ」作りです。そのままだと目の前でも射撃を選ぶので、上書きしました。

`-1` のときは近づくか横歩きになります。このとき保つ距離を答えるのが `GetKeepDistance()` です。

- 撃てるとき … 700(7m)
- 壁があるとき・撃たない設定のとき … 銃床打ちの射程まで近づく

壁があるのに7mで止まると、壁の前で立ったままになります。近づかせることで、見える所まで出てきます。

### 壁の調べ方

`UpdateSight()` が、銃兵の目の高さからプレイヤーの胸まで線を引き、`Stage::CollCheckCameraLine` で調べます。名前はカメラ用ですが、**閉じた扉も調べてくれる**ので使いました。10Fに1回だけ調べて、結果を `m_isSightBlocked` に覚えます。

この結果は、見張り中の「プレイヤーに気づくか」にも使っています(`EnemyPatrol::CanSeePlayer`)。気づく距離を5mから8mに伸ばしたので、壁越しに気づかないようにするためです。

## 6. 狙う：`UpdateAim` と `m_aimDir`

いちばん大事な所です。

```cpp
auto pre = std::dynamic_pointer_cast<EnemyAttackPre>(m_currentState);
const bool isLocked = pre && pre->IsLookLocked();
if (pre && !isLocked)
{
	//狙っている間だけ、銃口 → 狙う位置(横はプレイヤー、高さは自分の足元＋100) の向きに更新する
	m_aimDir = (狙う位置 - 銃口).Normalize();
}
```

`m_aimDir` を変えるのは、**予備動作の前半だけ**です。固定した後と撃っている間は触らないので、3発とも照準線と同じ向きへ飛びます。

**なぜ `m_targetPos` を使わないのか**: 敵には前から `m_targetPos`(踏み込む先)があります。しかし連撃の2発目からは、`EnemyAttack::Enter` がこれを「自分の前方の点」に書き換えます。これを狙いに使うと、2発目から弾が線とずれます。そこで、狙う向きは別の変数にしました。

`UpdateAim()` は、銃のモデルを動かした後に呼びます。線も弾も銃口から出るので、銃口の位置が決まっていないと計算できないからです。

## 7. 撃つ：`OnAttackFire`

`EnemyAttack` は、CSV の `attackColStart`(当たり判定が出るフレーム)に来たとき、1回だけ `OnAttackFire()` を呼びます。剣なら判定が出る瞬間、銃なら撃つ瞬間です。

```cpp
void EnemyGunner::OnAttackFire()
{
	if (!IsShootIndex(m_currentAttackIndex))return;//銃床打ち・リロードでは撃たない
	auto bullet = std::make_shared<EnemyBullet>(GetWeakPtr(), m_weapon->GetMuzzlePos(), m_aimDir, 威力);
	bullet->Init();
	m_firedBullets.push_back(bullet);//EnemyManager が取りに来る
}
```

`UseAttackCol()` は「体の前に殴りの判定を出すか」を答えます。銃床打ちのときだけ `true` です。射撃でも `true` だと、撃つたびに目の前へ見えない攻撃判定が出てしまいます。

## 8. 弾の持ち主は銃兵ではなく `EnemyManager`

```
EnemyGunner::OnAttackFire      弾を作って m_firedBullets に入れる
        ↓ 同じフレーム
EnemyManager::UpdateBullets    TakeFiredBullets() で受け取り、m_bullets に移す
        ↓ 毎フレーム
EnemyBullet::Update            動かす。IsFinished() なら一覧から消す
```

銃兵が弾を持つと、銃兵が消えたときに飛んでいる弾も一緒に消えます。受け渡すことで、**撃った後に銃兵を倒しても弾は飛び続けます**。バズーカ兵のロケットと同じ作りです。

`TakeFiredBullets()` の `swap` は、中身を丸ごと渡して自分を空にする書き方です。同じ弾を2回渡すことがありません。

## 9. 弾が当たるまで

`EnemyBullet::Update()` は1Fに60進みます。

**壁**は、点ではなく「前の位置から今の位置までの線」で調べます。1Fに60も進むので、点で調べると薄い壁をすり抜けるからです。

**プレイヤー**には、`EnemyBulletCol`(半径12の球)で当てます。`AttackCol` の子なので、ダメージ・ジャスト回避・同じ相手に2回当てない処理は、今までのものがそのまま動きます。変えたのは2つだけです。

- `ApplyPos()` … 元は「持ち主の前」へ動くので、何もしないようにして、弾の位置を自分で入れる
- `OnCollision()` … 元の処理を呼んだ後、当たったことを覚える。弾を消すため

**知っておくこと**: プレイヤーは被弾すると180F(3秒)無敵になります。3発は18F間隔なので、**続けて当たっても、ダメージは1発分(10)だけ**です。3連射は「痛い攻撃」ではなく「長く通れない線」として働きます。

## 10. 照準線の見え方

| いつ | 見え方 | 伝えたいこと |
|---|---|---|
| 追っている間 | 細くて薄い赤 | 狙われている |
| 固定してから撃つまで | 太くて明るい、芯が白っぽい | **今、横へ避ける** |
| 撃っている間 | 細い赤に戻る | まだ線の上は危ない(弾も見える) |

`UpdateAim()` は最初に必ず `Hide()` を呼び、射撃中だけ `Show()` します。**「消す処理」を書かなくても、出すのをやめれば消える**作りです。被弾で中断されても線は残りません。落下の煙が残ったバグと同じことを防いでいます。

描くのは `EnemyManager::DrawShots()` で、プレイヤーの後に呼びます。半透明の線は奥行き(Zバッファ)を書かないので、先に描くと、線の方が手前でもプレイヤーに上書きされるためです。

## 11. 攻撃権：撃つのは同時に1体だけ

攻撃権に種類を付けました。

| 種類 | 同時に持てる数 | 使う攻撃 |
|---|---|---|
| `Melee` | 2 | 剣・銃床打ち・ロケット・ボス |
| `Shoot` | 1 | 銃兵の射撃 |

枠を分けないと、銃兵が撃っている約3.5秒の間、剣兵が1体しか攻められなくなります。

返す処理は書いていません。`EnemyBase::ChangeState` が「攻撃の流れ(予備動作・攻撃・後隙)から抜けたら返す」を前からしているからです。リロードも `EnemyAttack` なので、**リロードが終わるまで次の銃兵は撃ちません**。ここがプレイヤーの斬り込む時間になります。

## 12. 撃たない銃兵：チャプター0のフェーズ3

部位破壊を覚える場面なので、ここの銃兵だけ撃ちません。`EnemyPersonality.csv` に `canShoot` の列を足し、この場面で使う性格 `EasyBreak` を0にしました。コードに「チャプター0なら」とは書いていません。ほかの場面でも、性格を付けるだけで撃たない銃兵を置けます。

## 13. 調整する場所

| 変えたいこと | 場所 |
|---|---|
| 狙う長さ | `EnemyGunnerAttack.csv` 射撃1発目の `preTime`(60) |
| 避ける合図の長さ | 同じ行の `preTime` − `preLookTime`(60−45) |
| 威力・射程 | 同じCSVの `attackPower`(10)・`attackRange`(1200) |
| 連射の間隔 | 同じCSVの `animTimeScale`(1)。上げると速くなる |
| 隙の長さ | リロードの行の `animTimeScale`(1) |
| 気づく距離 | `EnemyStatus.csv` の Gunner の `viewLength`(800) |
| 弾の速さ | `EnemyBullet.cpp` の `kSpeed`(60) |
| 撃つときに保つ距離 | `EnemyGunner.cpp` の `kKeepDistance`(700) |
| 同時に撃つ数 | `AttackTokenManager.cpp` の `kMaxShootCost`(1) |
| 線の太さ・色 | `EnemyAimLine.cpp` の先頭 |

CSV は、遊びながら F8 で読み直せます。下の4つと線の見た目はビルドが要ります。

## 14. 読む順番

コードを開くなら、この順がおすすめです。

1. `EnemyGunnerAttack.csv` … 流れの全体
2. `EnemyGunner::SelectAttackIndex` … 撃つかどうか
3. `EnemyAttackPre::Update` → `EnemyGunner::UpdateAim` … 狙って固定する
4. `EnemyAttack::AttackMove` → `EnemyGunner::OnAttackFire` … 撃つ
5. `EnemyManager::UpdateBullets` → `EnemyBullet::Update` … 飛ぶ
6. `EnemyBulletCol::OnCollision` → `AttackCol::EnemyAttackOnCollision` → `Player::OnDamage` … 当たる

## 15. 確認用の問題

答えは下にあります。先に自分の言葉で言えるか試してください。

1. `UseAttackCol()` が射撃でも `true` を返したら、どんなバグになる?
2. 2発目の向きに `m_targetPos` を使うと、なぜずれる?
3. 弾を `EnemyGunner` が持ち続けると、何が困る?
4. 弾の壁の判定を「今の位置の点」だけで調べると、何が起きる?
5. 銃兵が狙っている途中で斬られたとき、照準線を消す処理はどこにある?
6. リロード中、ほかの銃兵が撃たないのはなぜ?
7. 3発とも当たる位置に立っていても、HPが10しか減らないのはなぜ?

### 答え

1. 撃つたびに、銃兵の目の前にも見えない殴りの判定が出る。近づいたプレイヤーが、何も無い所でダメージを受ける。
2. 連撃の続きでは、`EnemyAttack::Enter` が `m_targetPos` を「自分の前方の点」に書き換えるから。
3. 銃兵が消えたときに、飛んでいる弾も消える。
4. 1Fに60進むので、薄い壁を飛び越えてすり抜ける。
5. 専用の処理は無い。`UpdateAim()` が毎フレーム最初に隠し、射撃中だけ出すので、射撃のステートを抜ければ出なくなる。
6. リロードも攻撃の流れのステートなので、攻撃権を持ったままだから。射撃の枠は1つしか無い。
7. 被弾後に180Fの無敵があり、残りの2発はその間に当たるから。
