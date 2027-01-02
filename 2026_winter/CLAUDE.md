# 2026_winter ゲーム本体 作業メモ

プロジェクト全体のサマリはリポジトリ直下の `CLAUDE.md`。ここには実装の詳細・作業ログ・TODO を書く。

---

## 作業ログ

### 2026-10-07 血殺(必殺技)演出・血しぶきエフェクト

#### 1. 必殺技中の赤いフォグ(お試し版)
- `Stage/BloodKillFog.h/.cpp` を新規作成。必殺技中に背景を赤で塗り、ステージだけに赤いフォグ＋暗い赤のカラースケールをかける。
- 発動条件は `BattleManager::GetIsUltimating()`。`SceneMain::NormalUpdate` でかかり具合(m_rate)を進め、`NormalDraw` で
  背景塗り → (キャラ描画) → ステージ前後に BeginStage/EndStage。キャラ・エフェクトにはフォグをかけない。
- 開始8F/終了15Fで実フレームのフェード(タイムスケールの影響なし)。
- **まとめてオフ**: `BloodKillFog.h` の `#define BLOOD_KILL_FOG_ENABLE 1` を 0 にすると全関数が何もしなくなる。
  完全に消すときは `[BloodKillFog]` で検索して呼び出しを消す(SceneMain.h/.cpp、Stage.h の GetStageViewHandle、vcxproj)。
- 調整値は `BloodKillFog.cpp` 先頭(フォグ距離 300/2000、背景＝フォグ色 120,0,0、ステージのカラースケール)。

#### 2. 血しぶきエフェクト(Effekseer MCPで制作)
- 場所: `data/Effect/Blood/`(テクスチャは `Blood/Texture/`)。1/20スケールで作成し、ゲームでは20倍で再生。
- 参考: NINJA GAIDEN 4 のプレイ動画(画面録画 2026-10-07 135639 / 225151)。
  原作の血は「つやのない平らな筋」＋「つやのある細い液体の糸」で、全方向ではなく一方向に噴き出す。色は少し青みのある深紅。
- **色は直接入れている**(白ベース＋ゲーム側で色を掛ける方式はやめた)。
- パターン(どれも同じノード構成: Burst / Jet / DarkShred / Droplets / Stream(None)+StreamBody(Track))
  - `BloodSplash`(A): +Z(横)に噴き出す
  - `BloodSplash_B`(B): 真上(+Y)に噴き上がる
  - `BloodSplash_C`(C): 横に低く扇状に広がる、液体の糸が多め
  - `BloodSplash_B_White`: Bの白い版(原作の血殺画面の白い飛沫)。量を約2倍にし、+Z(奥)側に8割ほど飛ぶ。黒い筋(DarkShred)を混ぜている。
- 液体の糸は Ribbon ではなく Track で作る(TrackSizeFor=尾, Back=先頭。左右を暗く中央を明るくしてつやを出す)。
- `Blood/Texture/` に前の版の未使用テクスチャが残っている
  (BloodDrop, BloodBlob, BloodDot, BloodSplat, BloodSplat2, BloodSpike, BloodStream, BloodShred, BloodSheet, BloodMist)。
  使っているのは BloodShred2 / BloodFlake / BloodSplatFlat のみ。不要なら削除してよい。

#### 3. 血しぶきのゲームへの組み込み
- `System.h` の `AsyncData` に `BloodSplashEffectA/B/C/White` を追加、`System.cpp` で読み込み・解放。
- `EnemyBase::OnDamage()` で再生(HPを減らした直後)。
  - 通常時: A/B/C からランダム(`GetRand(2)`)
  - 必殺技中: 白い版
  - 位置: 敵の足元＋高さ100(やられ判定の高さ)、スケール20、+Z を「プレイヤー→敵」の向きに回転(血は敵の向こう側へ飛ぶ)
- **必殺技判定の注意**: 必殺技の攻撃が当たった瞬間は、`AttackCol` が `OnDamage` を呼んだ**後**に `SetUltStart` するので、
  `GetIsUltimating()` はまだ false。そのため `other.GetTag().role == Collider::ColRole::UltAttack` も見て必殺技中と判定している。
- 調整値は `EnemyBase.cpp` 先頭(kBloodSplashHeight / kBloodSplashScale / kBloodSplashUltSpeed)。

#### 4. エフェクトをタイムスケールに合わせる
- `SceneMain::NormalUpdate` の `UpdateEffekseer3D(GetTimeScale() / kEffekseerFps)`(kEffekseerFps=60)。
  引数は「1フレームで進む秒数」なので /60 が必要(/60 なしだと60倍速になる)。
- **全エフェクトがスローに従う**。スロー用に遅く作ったエフェクトがあれば二重に遅くなるので通常速度版に差し替えること。
- **EffectManager**(`Managers/EffectManager.h/.cpp`、CollisionManager と同じシングルトン)でエフェクトの再生と更新をまとめた。
  - `Play(AsyncData, pos, rotY, scale)` で再生してハンドルを返す。
  - `SetOwnSpeed(handle, speed)` で、そのエフェクトだけタイムスケールに関係なく speed の速さにする(Collider/Animation の ownTimeScale と同じ考え方)。
    再生が終わるまで `Update()` が毎フレーム `speed / タイムスケール` を設定し直す(タイムスケール0のときは割らない)。
  - `Update()` を `SceneMain::NormalUpdate` の最後で1回呼ぶ。中で `UpdateEffekseer3D(タイムスケール / 60)` もしている。
  - 持ち主(敵など)が消えてもエフェクトは再生が続くので、マネージャーで管理している。
- 必殺技中の白い血は `SetOwnSpeed(handle, kBloodSplashUltSpeed)`(0.65、EnemyBase.cpp 先頭)で、スロー中も一定の速さで飛ぶ。

### 2026-10-08 UIManager の導入
- `UI/` に `FontManager` / `UIBase` / `UIManager` を追加し、vcxproj に登録した。
- UIManager は System 共通にはせず、**シーンごとに持たせる**方針(UIの寿命をシーンに合わせる・ポーズ中に下のシーンのUIを止めやすいため)。
  - `SceneMain` が `std::unique_ptr<UIManager> m_uiManager` を持つ。中の各UIは `shared_ptr<UIBase>`(シーン側でも参照を持てる)。
- 初期化は場面ごとに分ける: `UIManager::TitleInit()` / `InGameInit()`。
  中でUIを生成して `Add` し、`InitAll()` で各UIの `Init` を呼んで画像などのハンドルを生成する。前の場面のUIは `Clear()` で外す。
  ハンドルの解放は各UIのデストラクタで行う。
- SceneMain: `Init()` の最後で `InGameInit()`、`NormalUpdate` のカメラ更新後に `Update`、`NormalDraw` の3D/エフェクト描画後に `Draw`。
- UIBase の座標は `Vector3 m_pos`(floatなので描画時に int へキャストする)。
- **血殺UI**: `UI/KessatsuUI.h/.cpp`(UIBase継承)。2026_summer_refactoring の `GameScene::DrawUltKessatsuUI / DrawLastHitKessatsuUI` を移植。
  - 画像は `data/UI/blood_UI.png`(血) / `satu_UI.png`(殺) / `splash2_UI.png`(液体) をコピー。
  - `BattleManager::GetIsUltimating()` の間だけ表示。カメラが FinishingFirst/SecondCamera のときはラストヒット用の配置。
  - 元はレンダーターゲットに描いて引き伸ばしていたが、`Game::ScaleX/ScaleY/GetScale` で直接描画するようにした。
- **UIの描画レイヤー**: `UIBase::GetLayer()`(`UILayer::Back` / `Front`、基本は Front)。
  - `UIManager::DrawBack()` は Back だけ、`Draw()` は Front だけを描く。
  - SceneMain::NormalDraw の順番: 背景 → 敵 → ステージ → **DrawBack** → プレイヤー → エフェクト → **Draw**。
    2DのUIは深度を書かないので、後から描く3Dに上書きされる。そのため元の「プレイヤー → 敵 → ステージ」を並べ替えて、プレイヤーを最後にした。
  - KessatsuUI は Back(元と同じく文字がプレイヤーの後ろに出る)。

### 2026-10-08 頂点タイプ別シェーダー・血殺中に敵を黒くする
- `Managers/ModelShaderManager.h/.cpp`(シングルトン)を追加。SampleTPSGame の「モデルごとに4ボーン/8ボーンを分ける」仕組みを移植。
  - `Shader/MV1VertexShader.hlsl` をマクロ(SKINMESH / BONE8 / BUMPMAP)を変えて6回コンパイルし、
    `DX_MV1_VERTEX_TYPE_〜` を添え字にした配列に入れる。描画時に `MV1GetTriangleListVertexType` で頂点タイプを調べて選ぶ。
  - 1つのモデルの中で頂点タイプが混ざっていたら、メッシュごとに `MV1DrawMesh` で頂点シェーダーを切り替えて描く。
  - FREE_FRAME(9ボーン以上)はシェーダーを用意していないので、DxLibの標準シェーダーで描く(黒くならない)。
  - シェーダーは**実行時に** `D3DCompileFromFile` でコンパイルする(vcxprojでは None 扱い。ビルドでコンパイルしない)。
    `Shader/` の .h(VertexShader.h など)は 2026_summer からコピーしたDxLibのシェーダー用ヘッダ。
- 血殺中に敵を黒くする(2026_summer の EnemyBlackPS を移植): `Shader/EnemyBlackPS.hlsl`。
  - テクスチャのアルファだけ使い、色は黒(`kBlackColor`)。透明部分は clip で抜く。
  - PSの入力は VS_OUTPUT の先頭3つ(COLOR0/COLOR1/TEXCOORD0)だけ。BUMPMAP のときだけ VS_OUTPUT の途中に接線が入るので、全頂点タイプで共通な先頭だけ受け取る。
  - `SceneMain::NormalDraw` で `m_enemyManager->Draw()` の前後に `SetBlackMode(GetIsUltimating())` / `SetBlackMode(false)`。
  - 敵側は `MV1DrawModel` を `ModelShaderManager::GetInstance().DrawModel()` に置き換え(EnemySwordman本体・EnemyPart)。
    黒モードでないときはただの MV1DrawModel。
  - 2026_summer と同じく、黒くなるのは一瞬で切り替え(フェードなし)。

### 2026-10-08 プレイヤーの移動に慣性(加速・減速・切り返し)
- 速度をベクトルのまま「なりたい速度」へ1フレームに一定量ずつ近づける方式(速さだけでなく向きにも慣性がつく)。
- `m_rb.m_moveVel`(RigidBody) に今の移動速度を覚えておく。`m_rb.m_vel` は `Player::Update` で毎フレーム0にされ、
  CollisionManager でタイムスケールを掛けて書き換えられるので、慣性の保存には使えない。
- 共通処理は `PlayerState::UpdateMoveVel(targetVel, accel)`。近づけたあと `m_rb.m_vel = m_moveVel` を入れる。
  - Move: 入力の向き × `kMoveSpeed` へ `kAccel`(8Fで最高速)。FastRun: × `kRunSpeed` へ `kAccel`(15F)。Idle: 0 へ `kDecel`(8F)。
  - 向き(`m_targetVec`)は入力にすぐ合わせる。速度だけが遅れてついてくる。
- Idle/Move/FastRun の `Enter` で `m_rb.m_vel = m_moveVel` を入れる(切り替わったフレームに一瞬止まらないように)。
- `Player::ChangeState` で Idle/Move/FastRun 以外に移ったら `m_moveVel` を0にする(攻撃・回避の後に滑らないように)。`ForceIdleState` でも0にする。
- 真後ろへの切り返しは、一度止まってから逆に加速する(Moveで約16F)。重ければ、逆向き入力のときだけブレーキを強くする。

### 2026-10-10 被弾側で弱攻撃・強攻撃を判別できるようにした
- `ComboChain01.csv` の index の後(攻撃力の前)に `attackType` 列を追加。値は `AttackType`(-1:なし 0:弱 1:強 2:スキル)。
  - 切り上げ攻撃(7)・ダッシュ攻撃(14)はひとまず -1。
- `ComboNodeType` に `AttackTypeCol = 4` を追加し、後ろの列番号を1つずつずらした(`AttackType` だと enum class と名前がぶつかる)。
- `ComboNode::attackType` → `CreateAttackCol` で `AttackData::attackType` に入れる。敵の `OnDamage` では `data.attackType` で判別できる。
  - `AttackData::attackType` は初期値 None なので、ドロップ攻撃・必殺技・敵の攻撃は None。
- `m_attackType`(PlayerStateAttack)はコンボ2段目以降 None になるので、判別には使わないこと。

### 2026-10-11 敵の攻撃予備動作ステート(EnemyAttackPre)
- `Character/Enemy/State/Attack/EnemyAttackPre.h/.cpp` を追加。遷移は **Chase → AttackPre → Attack**
  (予備動作は攻撃直前・攻撃距離で出す方針。先に予備動作→追跡だと、攻撃までの時間が距離で変わって読めなくなるため)。
- アニメは CSV の `AttackPre1`(Combo_Attack_Wave_05_02)。ループなし、終わったら `EnemyAttack` へ。
- 予備動作中はその場で止まる。アニメの rate が `kAttackPreTrackEndRate`(0.6)まではプレイヤーの方を向き、`m_targetPos` も更新する
  (EnemyAttack は m_targetPos に向かって踏み込むため)。それ以降は向きを固定して、見てから避けられるようにする。
- 呼び出し元を差し替え: `EnemyChase`(2か所)、`EnemyBase::NextAfterIdle`。`SetDebugIdle` の対象にも追加。
- 攻撃権の処理は未実装。`Enter` / `Exit` に TODO を置いてある(中断されたときに攻撃権を返すのを忘れないこと)。

### 2026-10-11 敵の戦闘まわりのバグ修正(4件)
- **攻撃のクールタイム**: `m_attackCoolTime` を減らす処理が無く、1回攻撃した後は `CanMeleeAttack` がずっと false だった。
  `EnemySwordman::Update` で毎フレーム減らすようにした。
  - `EnemyChase` の「目的地に着いたら距離に関係なく攻撃」(このバグの回避策だった)をやめ、クールタイム中なら `EnemyCaution` へ。
- **死亡処理**: HPを減らすだけで死ななかった。`EnemyBase::OnDamage` に HP<=0 の処理を追加。
  - 地上で普通の攻撃 → その場で `EnemyDie`
  - 叩きつけ(knockBack.y<0)・キリモミ → `m_isDieOut` を立てて HitDrop へ。着地で `EnemyDie`(元からある処理)
  - 空中・打ち上げ → HP1を残す(空中では死なない)
  - 死亡済み・死亡吹っ飛び中の被弾チェックをガード判定より前に移動(死体がガードに入らないように)
  - `EnemyDie::Enter` でやられ判定を消す。`EnemyBase::ApplyPos` で死体は AirFall にしない(着地後Idleで生き返るのを防ぐ)
- **攻撃判定の位置**: AttackCol::ApplyPos の前方50＋半径80で、背中側にも30はみ出していた。
  `EnemyAttack` で前方に60足して(中心は110前)、半径を70にした。後ろの端が体の半径(40)より前になる。
  `EnemyAttack::Enter` の `ToPlayerLook()` を削除(予備動作で固定した向きを向き直さない)。
- **アニメの二重更新**: `EnemySwordman::Update` と各State(Idle/Guard/GuardBreak/Hit系/Air系/Die/KnockBack/KnockDown)の両方で
  `m_anim.Update` していて、それらのStateだけ2倍速だった。Stateからは消し、Swordmanで `m_anim.Update(m_ownTimeScale)` を1回だけ呼ぶ。
  - **アニメ速度・終了タイミングがこれまでの半分の速さに戻る**ので、Idle/被弾/ガードブレイクなどの見た目や長さの再調整が要るかも。
  - 今後Stateを作るときも、State内で `m_anim.Update` を呼ばないこと。

### 2026-10-11 OnDamage 中の接地判定
- CollisionManager は判定の前に `m_isFloor` を false に戻し、床への吸着(SnapToGround)は全部の OnCollision が終わってから行う。
  そのため `OnCollision` / `OnDamage` の中では `IsFloor()` がほぼ false になる。
- `Collider::WasFloor()`(前のフレームの接地状態)を追加。`EnemyBase::OnDamage` のガードの条件(弱攻撃＋地上)と、地上で死ぬ判定はこちらを使う。
- 当たり判定の処理の中で接地を見るときは `WasFloor()` を使うこと。

### 2026-10-11 敵のデバッグ表示
- 敵の頭の上に「ステート名＋情報」「HP / 攻撃クールタイム(CT)」を出す。足元に向きの線(先に球)、予備動作・攻撃中は踏み込み先(m_targetPos)への線。
  - 文字色はステートの種類: 移動・待機=白、予備動作=オレンジ、攻撃=赤、被弾・空中=黄、ガード=水色、死亡・処刑=灰。
  - 情報を出しているステート: AttackPre(経過/長さ、向き固定後は「固定」)、Attack(rate、判定中は「判定ON」)、Idle・Caution(経過/長さ)、Guard(ゲージ・経過)。
- **F3** で表示を切り替える(最初は表示)。`SceneMain::NormalDraw` の `#ifdef _DEBUG` 内、UIの後で `EnemyManager::DebugDraw()` を呼ぶ。
- 仕組み: `EnemyStateBase` に `GetName()`(純粋仮想)/ `GetDebugCategory()` / `GetDebugInfo()` を追加。
  **新しいStateを作るときは GetName を必ず実装する**(種類がMove以外なら GetDebugCategory も)。
  各Stateの `DebugDraw()` は3Dの補助線用として残した(Patrolの経路・視界)。左上に出していた "EnemyState:〜" の文字は削除。
  `EnemyBase::DebugDraw()` が共通処理(純粋仮想をやめて実装を持たせ、EnemySwordman の override は削除)。
- 当たり判定の線の色を役割で分けた(`Collider::DebugDraw`): 敵の攻撃=赤、プレイヤーの攻撃=薄い赤、やられ判定=青。
- `std::format` の書式文字列に日本語を入れないこと(Shift-JISの2バイト目が `{` `}` と同じ値になることがある)。日本語は引数で渡す。

### 2026-10-11 敵の判断のステート遷移を仮想関数にした
- **詳細は `Character/Enemy/EnemyStateTransition.md`**(どの関数がいつ・どこから呼ばれるか、初期の遷移先、この先の使い方)。
- `EnemyBase` に `NextOnArrived` / `NextAfterCaution` / `NextAfterAttack` / `NextOnPlayerFound` / `NextAfterRecover` を追加(既存の `NextAfterIdle` と合わせて6個)。
  各Stateの判断の遷移(計11か所)をこれらの呼び出しに差し替えた。初期の遷移先は元と同じなので、動きは変わらない。
- 打ち上げ→落下→着地、予備動作→攻撃などの「流れ」の遷移は各Stateに直接書いたまま。
- EnemySwordman ではまだ上書きしていない。

### 2026-10-12 攻撃の後隙ステート(EnemyAttackEnd)
- `Character/Enemy/State/Attack/EnemyAttackEnd.h/.cpp` を追加し、vcxproj/filters に登録。遷移は **Attack → AttackEnd → Back**。
  - `NextAfterAttack` の初期の行き先を AttackEnd に変更。`NextAfterAttackEnd`(仮想関数)を追加し、初期は Back。
- 中身: アニメは変えない(攻撃アニメはループなしなので最後の姿勢で止まる)。その場で止まり、向きも頭も動かさない。
  `kAttackEndTime`(40F、EnemyAttackEnd.cpp 先頭)で次へ。
- **後隙中は弱攻撃でもガードしない**(`EnemyBase::OnDamage` のガード条件に追加)。被弾すれば通常どおりHit系に移る。
- デバッグ表示の種類に `Recovery`(緑)を追加。`SetDebugIdle` の対象にも追加。
- 攻撃のクールタイム(120F)は今まで通り Attack の終わりで入るので、後隙の40Fもクールタイムに含まれる。

### 2026-10-12 弾きステート(EnemyParry)の土台
- `Character/Enemy/State/General/EnemyParry.h/.cpp` を追加し、vcxproj/filters に登録。**まだどこからも入らない**(土台だけ)。
- 中身: 仮のアニメ(BlockHit)、その場で止まってプレイヤーの方を向く、ガードゲージを0に戻す、`kParryTime`(30F・仮)で
  `NextAfterParry()`(仮想関数を追加、初期は AttackPre=反撃)へ。デバッグ表示はガード系の水色。
- 未定(TODOを置いてある):
  - 弾く条件(案: ガード中に弱攻撃でゲージがたまったら弾く、強攻撃ならガードブレイク。今はゲージがたまるとガードブレイク)
  - プレイヤーをひるませる処理(`Player::OnParried` を作り、ダメージ・無敵時間を通さずにひるませる。最初は PlayerStateHit を使い回す案)
  - 弾き用のアニメ(敵のアニメCSVに無い)
  - 弾いている間に攻撃が当たったときの扱い(案: 無視する)
- 調整の注意: プレイヤーのひるみ時間 > 反撃の予備動作 だと反撃が必ず当たる。ひるみ明けに回避が間に合う長さにする。

### 2026-10-12 弾かれたプレイヤーのステート(PlayerAttackParried)の土台
- `Character/Player/Defence/PlayerAttackParried.h/.cpp` を追加し、vcxproj/filters に登録。Player.h に include と friend を追加。
  (名前は依頼どおり。他のプレイヤーのStateは `PlayerState〜` なので、揃えるなら `PlayerStateAttackParried` に改名する)
- 中身: 仮のアニメ(Hit)、横の速度を止める、`kParriedTime`(30F・仮)たったら PlayerStateHit と同じく Idle/Move/Fall へ。
  ダメージ・無敵時間は無し。
- `Player::OnParried()` を追加(死亡中は何もしない)。`EnemyParry::Enter` から呼ぶようにした(EnemyParry自体はまだどこからも入らない)。
- 未定(TODO): 弾かれた用のアニメ、必殺技中・スキル攻撃中に弾かれたときの扱い、空中で弾かれたとき(今は30F浮いたまま止まる)。

### 2026-10-12 アニメのブレンドフレーム数を指定できるようにした
- `Animation::ChangeAnim` / `ChangeAnimWithModelHandle` の最後に `blendFrame` 引数を追加(デフォルト -1)。
  - 負の値: 今まで通り `kAnimChangeFrame`(20F)。0: 即切り替え(0除算しないよう AnimBlend で分岐)。
  - 例: `m_anim.ChangeAnim("Hit", false, 1.0f, -1.0f, 0.0f, 5.0f);`
- 違うモデルへの切り替え(Init経由)はブレンドしないので blendFrame は使われない。
- `ComboChain01.csv` の endFrame の隣に `blendFrame` 列を追加(空欄なら20F)。`ComboNodeType::BlendFrame = 21` を追加し後ろを1つずつずらした。
  `ComboNode::blendFrame` を通常攻撃・スキル攻撃・ダッシュ攻撃の ChangeAnimWithModelHandle に渡している。

### 2026-10-12 敵の攻撃データの外部化(読み込みまで)
- `data/Enemy/EnemySwordmanAttack.csv` を追加(Shift-JIS、ComboChain01.csvと同じく1行目列名・2行目説明・#はコメント)。今は「横斬り」1行だけで、値は今までのコードの定数そのまま。
- プレイヤー(ComboNode)と同じ形: DataManager は生データだけ持ち、解釈は EnemyBase でする。
- `EnemyBase.h` の先頭に、1行分の構造体 `EnemyAttackNode` と列番号 `EnemyAttackNodeType`(ComboNodeTypeと名前がぶつかるので enum class)。
- `DataManager::LoadEnemySwordmanAttackRawData()` / `GetEnemySwordmanAttackRawData()`(生データ)。
- `EnemyBase::InitializeAttackList(rawData)` で `m_attackList` を作る(EnemySwordmanのコンストラクタで呼ぶ)。要素の番号=index(CSVはindex順に並べる)。
  - 読み取りはプレイヤー(InitializeComboChain)と同じ書き方。列番号は `struct EnemyAttackNodeType { enum : int {...}; }`(ComboNodeTypeと名前がぶつからないように構造体に入れている)。
  - 空欄にできるのは「空欄なら〜」と書いた列だけ(再生速度・止めるフレーム・ブレンド・SE)。**最後の列(nextAttack)は空欄だと列数不足になるので -1 を入れる**。ステータスCSVも同じ書き方。
  `GetAttackNode(index)` / `GetCurrentAttackNode()`、`m_currentAttackIndex`。
- CSVの列: preBlendFrame・animEndFrame を追加、endTime → attackEndTimeFrame、attackColStart〜moveSpeedDuringCol を blendFrame の後ろへ。
- Qで `EnemySwordmanAttack.csv` を読み込み直す(EnemySwordman::Update。プレイヤーのComboChainと同時に読み直される)。
- AttackPre / Attack / AttackEnd はユーザーが node の値に置き換え済み。
- 攻撃の選択: `EnemyBase::SelectAttackIndex()`(クールタイム中なら-1、距離が attackRange 以内の攻撃からランダム。attackRange<=0 は単体では選ばない)。
  `NextAfterIdle` / `NextOnArrived` で選んで `m_currentAttackIndex` に入れる。Chase は「出せる攻撃があるか」だけ見る。`NextAfterParry` は0固定(仮)。
- Chase の近づく距離・Caution の回る半径は `GetMaxAttackRange()`。`CanMeleeAttack` と `kEnemyMeleeAttackRange`(3か所)は削除。
- 注意: `EnemyAttackPre` の `17.54f` は開始フレームではなく endFrame(引数の順番)。CSVの preAnimEndFrame に入れてある。

### 2026-10-12 敵のステータスの外部化(読み込みまで)
- `data/Enemy/EnemyStatus.csv`(Shift-JIS、1行=1種類、typeは配置CSVと同じ名前)。値は今までの定数そのまま。警戒移動は倍率ではなく速度(4×0.5=2)。
- 攻撃と同じ形: `DataManager::LoadEnemyStatusRawData()` / `GetEnemyStatusRawData()` / `ReloadEnemyStatusRawData()`(生データ)、
  `EnemyBase.h` に `EnemyStatus` / `EnemyStatusType`、`EnemyBase::InitializeStatus(rawData, type)` で自分のtypeの行を `m_status` に入れる。`GetStatus()`。
- EnemySwordman はコンストラクタと Q の読み込み直しで呼ぶ(type は `kStatusType` = "Swordman")。
- 各所の定数は `m_status.xxx` に置き換え済み(HP・当たり判定・部位破壊のボーン、速度、ガード、被部位破壊率、AIの判断、視界、ダウン時間)。
  HP・当たり判定は生成時にしか使わないので、Qで読み直しても今いる敵には反映されない。
- `airStayTime` は全敵共通なのでCSVから外し、`EnemyAirStay.cpp` の定数のまま。
- Idle後の抽選は1回にまとめた(`IsHitRate(chaseRate)`)。前は rand を2回引いていて実質 Chase75%/Caution25% だった。
- `EnemyKnockBack` はどこからも使われていない(knockBackTime も今は効いていない)。
- 方針: 種類ごとの標準値はこのCSV。Unityの配置CSVには「この1体だけ変えたい値」(HP・視界など)だけを上書き用の列として後で足す(空欄なら標準値)。

### 2026-10-12 被弾後の確定ヒット(ガードしない段数)
- `EnemyStatus.csv` の guardBreakTime の後に `forceHitCount`(3) / `forceHitResetTime`(60F) を追加。
- `EnemyBase::OnDamage`: ダメージが通ったら `m_forceHitCount = forceHitCount`。残りがある間の弱攻撃はガード抽選をせず1減らして当てる。
  確定ヒットで当たった分や、残りがある間の強攻撃では補充しない(使い切ると次の弱攻撃から抽選に戻る)。
- `EnemySwordman::Update`: 最後の被弾から `forceHitResetTime` たつと残りを0にする。

### 2026-10-12 敵の攻撃CSVに attackFinishFrame を追加(読み込みまで)
- `EnemySwordmanAttack.csv` の animEndFrame の後に `attackFinishFrame`(攻撃を終えて後隙へ移るフレーム、空欄なら-1=アニメの最後まで)。
- `EnemyAttackNode::attackFinishFrame` / `EnemyAttackNodeType::AttackFinishFrame` を追加し、`InitializeAttackList` で読む。
- **まだ使っていない**。EnemyAttack は今もアニメ終了(GetAnimEndFlag)で次へ移る。

### 2026-10-13 敵の攻撃権(AttackTokenManager)
- `Managers/AttackTokenManager.h/.cpp`。**シングルトンではなく BattleManager が `shared_ptr` で持つ**。`BattleManager::Init()`(SceneMain::Init で呼ぶ)で作る。
  `GetAttackTokenMgr()` は weak_ptr を返すので、`System::GetInstance().GetBattleMgr()->GetAttackTokenMgr().lock()` して使う。BattleManager はシーンごとに作り直すので、前のシーンの攻撃権は残らない。
- 中身: 同時に使える重さの合計 `m_maxCost`(2)、攻撃ごとの重さ `cost`(省略で1)、全体の攻撃間隔 `kGlobalAttackInterval`(30F。誰かが取ってから次に渡すまで)。
  名簿 `m_holders` は weak_ptr + cost。比べるのは `GetId()`(Collider のID)。
- 取る: `NextAfterIdle` / `NextOnArrived` で、攻撃を選べたときだけ `Request`。取れなければ今まで通り Chase/Caution(Caution → Chase → 着いたらまた頼む、のループで待つ)。
- 返す: `EnemyBase::ChangeState` で「攻撃の流れ(AttackPre/Attack/AttackEnd)から、それ以外に移ったとき」に `Release`(被弾・処刑などの中断も含む)。返すのは AttackEnd → Back のとき。
  - 「攻撃の流れから移ったとき」だけにしているのは、敵の Init の最初の ChangeState が BattleManager を作る前(SceneMain::Init)に呼ばれ、`GetBattleMgr` の assert に当たるため。
- 保険: `AttackTokenManager::Update`(`BattleManager::Update` の中で呼ぶ)で、消えた敵・死んだ敵の分を回収する。
- `BattleManager::Update` は System::Update の中ではなく、`SceneMain::NormalUpdate` の `System::Update()` の直後で呼ぶようにした(Systemでタイムスケールを戻した後に更新するため)。
- `NextAfterParry`(弾き後の反撃)は攻撃権を見ずに攻撃する(ひとまずこのまま)。持っていなくても攻撃後の Release は何もしないだけ。
- EnemyAttackPre の攻撃権の TODO は消した。
- デバッグ表示(F3): 攻撃権を持っている敵は足元に紫の輪＋頭の上に「TOKEN」。左上(10,130)に `AttackToken:使用/上限 Interval:残り`。

### 2026-10-14 フォルダ整理(案A)
- **これより前のログに出てくるパスは整理前のもの**。対応表(全ファイル・全include)は `../進捗/ファイル整理_変更一覧.md`。
- 今の構成:
  - `Main/` Application, Game, System, Input, IDManager, imguiApp, main
  - `Scene/` SceneMain(PauseScene などと同じ場所)
  - `Battle/` BattleManager, AttackTokenManager
  - `Collision/` 旧 Collider/ の全部 ＋ CollisionManager, CollisionChecker, FixNextPosition ＋ AttackCol, HitCol, JustDodgeCol, SkillAttackCol
  - `Character/` CharacterBase, Animation
    - `Player/` Player, PlayerState, PlayerEnums, PlayerWeapon(旧 Base/ を直下へ)。`Player/State/{Attack, Defence, Locomotion}`
    - `Enemy/State/` EnemyStateBase。`Locomotion/`(Idle, Chase, Patrol, Caution, Back)、`Defence/`(Guard, GuardBreak, Parry)、
      `Hit/`(AirFall, AirStay を追加)、`Attack/`(変更なし)。General/ は廃止
  - `Render/` ModelShaderManager, EffectManager, BloodKillFog。`Render/Shader/`(旧 Shader/)
  - Camera/, Stage/, UI/, Math/, DataLoader/ は変更なし。Managers/, Collider/, Shader/ は廃止
- 追加のインクルードディレクトリは `$(ProjectDir)` にした(Player の各フォルダと Character は外した)。
  **新しい include はプロジェクト基準で書く**(例 `#include "Main/System.h"`)。同じフォルダならファイル名だけ。
- シェーダーは実行時に読むので、`ModelShaderManager.cpp` のパスを `Render/Shader/...` に変えた。
- Debug/Release(x64) とも Rebuild が通ることを確認済み。ゲームの起動確認はまだ。

### 2026-10-16 フェーズ進行 Step1(PhaseManagerへ移すだけ)
- `Battle/PhaseManager.h/.cpp` を追加し、vcxproj/filters に登録。`SceneMain` が `shared_ptr` で持つ(EnemyManager は weak_ptr で参照)。
  - `Init(enemyManager, spawnData)`: 配置データのフェーズ番号を集め(`m_phaseList`、小さい順・重複なし)、EnemyManager に `SetSpawnData` して最初のフェーズを始める。
  - `Update()`: `SceneMain::NormalUpdate` の `m_enemyManager->Update()` の直後で呼ぶ。全滅していたら `ChangePhase(FindNextPhase())`。
  - `m_currentPhase`: 0=始まっていない、-1=全フェーズ終わった。
- EnemyManager に残したもの: `SetSpawnData` / `StartPhase(phase)`(public にした) / `IsPhaseEnemiesAllDead()`。
  `StartSpawn` / `UpdatePhase` / `FindNextPhase` / `m_currentPhase` / `GetCurrentPhase` は削除。
- Debug(x64) のビルドは通った。**ゲームでの確認はまだ**(全滅で次の敵が出るか)。
- 新しいファイルは **UTF-8(BOM付き)・CRLF** で保存すること(他のファイルに合わせる)。

### 2026-10-16 フェーズ進行 Step2 の1〜3(遷移表の読み込みまで)
- `Stage/PhaseFlowData.h`: `PhaseConditionType` / `PhaseEvent` / `PhaseTransition`(1行分)。vcxproj/filters に登録。
- `DataManager::LoadPhaseFlow(stageNumber)` / `GetPhaseFlow()` / `GetPhaseFlowFilePath()`、`StringToPhaseCondition` / `StringToPhaseEvent`。
  - パスは `data/Stage/PhaseFlow/PhaseStage003.csv`。event列は省略可(None)。知らない condition/event の行は飛ばす。
  - Timer/KillCount の `intParam`、EnterArea の `areaIndex` はまだ読んでいない(Step4/5)。
- `data/Stage/PhaseFlow/PhaseStage003.csv` に今と同じ流れ(0→1→…→6→-1、全部 AllDead)を書いた。
- Step2の4(Initまで): `SceneMain::Init` で `LoadPhaseFlow` して `PhaseManager::Init(enemyMgr, spawnData, flow)` に渡す。
  - 遷移表が空・Start の行が無いときは assert。`from=0, condition=Start` の行で `ChangePhase(to, event)`。
  - `m_phaseList` / `FindNextPhase` は削除。`ChangePhase` に event 引数を追加(処理はまだ)。
  - Update / IsConditionFulfilled / ChangePhase はユーザーが書いた(Start と AllDead(param空)のみ対応)。
    ChangePhase は to=-1 でも event を処理する(敵を出すのは next>0 のときだけ)。

### 2026-10-16 フェーズ進行 Step3(デバッグ表示)
- `EnemyManager::m_totalKillCount`: `UpdateCorpses` で新しく死んだ敵を死体リストに入れるときに+1。`GetTotalKillCount()`。
- PhaseManager: `m_phaseFrame`(実フレーム、Updateで+1)、`m_killCountAtPhaseStart`(ChangePhaseで記録)、
  `GetPhaseKillCount()` = 合計 − フェーズ開始時。前のフェーズの生き残りを倒した分も数える。
- `PhaseManager::DebugDraw()`: (10,150) に `Phase / Frame / Kill`。`SceneMain::NormalDraw` の `#ifdef _DEBUG` で EnemyManager の DebugDraw の次に呼ぶ。
- ビルドは通った。**ゲームでの確認(Step2・3とも)はまだ**。

### 2026-10-16 フェーズ進行 Step5 の2(エリアCSV)
- `data/Stage/PhaseAreas/Stage003.csv` を追加。列は `#name,posX,posY,posZ,halfExtentX,halfExtentY,halfExtentZ,rotYDeg`(壁ゾーンから type/isActive を抜いた形)。
  - `Area_Test`(0,0,4000 / 500,300,300): 確認用。フェーズ1の敵の近く(床 y=0 あたり)。
  - `Area_H0` / `Area_Boss`: 設計メモの例の値そのまま。実際の地形に合わせて直す。
- position は箱の中心。足元の高さが 中心±halfExtentY に入らないと判定されない。

### 2026-10-16 フェーズ進行 Step5 の3(エリアCSVの読み込み)
- `Stage/PhaseAreaData.h`: `PhaseArea`(name / position / halfExtents / rotYDeg)。vcxproj/filters に登録。
- `DataManager::LoadPhaseAreas(stageNumber)` / `GetPhaseAreas()` / `GetPhaseAreaFilePath()`。列番号は `PhaseAreaColumn`(無名namespace)。
  - **try を使わない形**。数値の欄が空欄・文字だと `std::stof` の例外で止まる(どの行かは出ない)。列不足の行は飛ばす。
  - 敵配置の `EnemySpawnColumn::RotYDeg` と名前がぶつかるので、列名は `AreaName` / `AreaPosX` … `AreaRotYDeg` にした。
- **まだどこからも呼んでいない**。次は SceneMain で読んで PhaseManager::Init に渡す(手順4〜)。
- (2026-10-17 確認) Step4 はコードに入っていた: `IsConditionFulfilled` で AllDead の param(グループ指定 → `EnemyManager::IsGroupAllDead`)・Timer(`m_phaseFrame`)・KillCount(`GetPhaseKillCount`)、`LoadPhaseFlow` で `intParam` を読む。
- ここではビルドできないので、DxLib を仮の定義にして DataManager.cpp の文法だけ確認した。VS でのビルドはまだ。

### 2026-10-16 Stage フォルダの整理・使っていない箱CSVの削除
- 削除: `StageCsvIO.h/.cpp`、`StageObjectData.h`、`StageObject.h/.cpp`(どこからも使われていなかった BOX 配置CSV)。
  `Stage` の `LoadStageObjects` / `ClearStageObjects` / `m_stageObjects`(と Draw・デストラクタの呼び出し)も外した。
- 今の構成:
  - `Stage/` Stage, StageInfo, SkyBox(SkyBox は今どこからも使われていない)
  - `Stage/WallZone/` WallZone, WallZoneData, WallZoneEditor
  - `Stage/Phase/` EnemySpawnData, PhaseFlowData, PhaseAreaData(CSV 1行分の構造体)、PhaseAreaEditor(10/17追加)。PhaseManager は `Battle/` のまま
- 直した include はプロジェクト基準で書いた(例 `"Stage/Phase/EnemySpawnData.h"`、`"Math/Vector3.h"`)。vcxproj/filters のパスも変更。
- ここではビルドできないので、include のパスが全部見つかることだけ確認した。**VS でのビルドはまだ**。

### 2026-10-17 フェーズ進行 Step5 の4〜(EnterArea・エリアエディタ)
- `PhaseManager::Init(enemyMgr, player)`: 遷移表・エリア・敵配置は Init の中で DataManager から取る(Load は SceneMain で先に済ませる)。
- 名前→番号は `ResolveAreaIndex()`(見つからなければ -1)。Init では `GetMissingAreaNames()` が空でなければ assert。
- `IsInArea`: `BoxShape::WorldToLocalDir` でプレイヤーの位置を箱のローカルに直して比べる。足元 = `GetRigidBody().GetPos()`。
- `DrawAreas(selected)`: 黄=通常、赤=プレイヤーが中、白=選択中。Debug ビルドでは普段から描く(編集モード中はエディタ側で描く)。
- `Stage/Phase/PhaseAreaEditor`(WallZoneEditor とほぼ同じ作り): ステージ編集モードで「Phase Area Editor」ウィンドウ。
  追加(カメラ注視点/プレイヤー足元)・複製・削除・名前/位置/大きさ/回転・床に落とす・Undo/Redo・Load/Save(`DataManager::SavePhaseAreas`)。
  - 編集はその場で `PhaseManager::SetAreas` に入る(番号も引き直す)。遷移表で使っている名前が無くなると赤字で出る。
  - Ctrl+Z/Y は触っているウィンドウだけ(WallZoneEditor にも同じ条件を足した)。
- MSBuild(Debug x64)でビルドは通った。**ゲームでの確認はまだ**。

### 2026-10-17 フェーズ終了でリザルトへ遷移
- `BattleManager::SetIsBattleEnd / GetIsBattleEnd` を追加。`PhaseManager::ChangePhase` で next=-1 のときに立てる。
- `SceneMain::NormalUpdate` の最後でフラグを見てフェードアウト → `FadeOutUpdate` で `ResetScene<ResultScene>()`。
  PhaseManager から直接 ResetScene しないこと(Update 中に SceneMain が破棄される)。
- `Scene/ResultScene.h/.cpp`(仮、文字だけ)。Aで `StageSelectScene` へ。vcxproj/filters に登録。
- 注意: PhaseManager::Init は BattleManager を作る前に呼ばれるので、Start の行で直接 -1 に行くと GetBattleMgr の assert に当たる。
- MSBuild(Debug x64)でビルドは通った。**ゲームでの確認はまだ**。

### 2026-10-17 敵のデバッグ表示にグループ名
- `EnemyBase::DebugDraw`: `m_groupId` が空でなければ、ステート名の上(TOKEN があればさらにその上)に緑で `Group:〜` を出す。

### 2026-10-17 ガードブレイクのチャンス状態(PlayerStateGuardBreakChance)の土台
- バトルデザイン: 弱→強はガード崩し(打ち上げない)。ブレイクしたら自動でチャンス状態に入り、時間内にYで打ち上げ派生(案A)。
- `Character/Player/State/Attack/PlayerStateGuardBreakChance.h/.cpp` を追加し、vcxproj/filters に登録。Player.h に include と friend。
- 流れ: `EnemyGuardBreak::Enter` → `player->RequestGuardBreakChance(owner)`(通知だけ) → 次の `Player::Update` の
  `UpdateGuardBreakChance()`(State更新の前)で遷移。敵から直接 ChangeState しないのは、当たり判定の処理中に攻撃判定を消さないため。
  - 入る条件: 今のStateが `PlayerStateAttack` かつ地上。通知は毎回消す(条件を満たさなくても持ち越さない)。
  - ターゲットは State のコンストラクタで `player->m_guardBreakChanceTarget` から受け取る。そのため reset は ChangeState の**後**。
- 中身(仮): Idleアニメ、その場で止まる、`kChanceTime`(60F)で Idle/Move へ。敵が消えた・GuardBreakが終わったら終了。
  Bで回避。Yは **TODO(今は Idle/Move に戻るだけ)**。
- TODO: 打ち上げ攻撃のステート、専用カメラ(Enter/Exit)、スロー・演出。
- MSBuild(Debug x64)でビルドは通った。**ゲームでの確認はまだ**。

---

### 2026-10-17 打ち上げ攻撃ステート(PlayerStateGuardBreakAttack)の土台
- `Character/Player/State/Attack/PlayerStateGuardBreakAttack.h/.cpp`(`PlayerStateAttackBase` 継承)を追加し、vcxproj/filters・Player.h(include/friend)に登録。
- `PlayerStateGuardBreakChance` で Y を押すとここへ遷移する。

### 2026-10-17 打ち上げ攻撃(PlayerStateGuardBreakAttack)の中身
- **スキル0(index 15) → 切り上げ(index 7) → 先行入力があれば PlayerStateAttack(空中攻撃1)**。
  2段で1つの演出なので自分に遷移せず、State内の `Phase`(Skill0 / UpAttack)で切り替える(Enter/Exit は1回ずつ)。
  - `StartPhase`: 前の判定を消す → `currentComboIndex` をその段に → アニメ → (切り上げのみ RootMotionCancel::Up) → `InitVerticalMove` → `CreateAttackCol`。
  - Skill0: 当たったらカメラの注視点を敵に(`m_isCameraFocusOverride`。SkillAttack の UpdateLaunchCamera と同じ)。cancelFrame で当たっていれば切り上げ、外れたら Idle/Move。
  - UpAttack: X/Y の先行入力 → cancelFrame で `PlayerStateAttack(弱/強)`。なければアニメ終了で Fall(地上なら Idle/Move)。回避・ジャンプのキャンセルは無し。
  - Exit: currentComboIndex=None、isHit/鴉/カメラ注視点を戻す、判定を消す。
- スキルゲージは消費しない(ブレイクのご褒美)。振りのSEは PlayerStateAttack 側も全部コメントアウトなので入れていない。
- 打ち上げの量は CSV の knockBack のまま。**打ち上げの処理・CSVはユーザーが作り直す予定**。
- (追記) スキル0・切り上げの行を使い回すのをやめ、`ComboChain01.csv` の最後に専用の行を追加した。
  `ガードブレイクアタック0`(index 20、スキル0のコピー) / `ガードブレイクアタック1`(index 21、切り上げのコピー)。どちらも attackType=4(GuardBreakAttack)、nextLight/nextHeavy は空欄。
  `ComboIndex::GuardBreakAttack0/1` を追加。判定は通常の `CreateAttackCol`(attackType は CSV から入る)。
- `EnemyGuardBreak::CanChangeHit` の `else true;` → `else return true;` に直した(C4715 が消えた)。
- MSBuild(Debug x64)でビルドは通った。**ゲームでの確認はまだ**。

### 2026-10-18 銃の敵(EnemyGunner)
- `Character/Enemy/EnemyGunner.h/.cpp`(EnemySwordman のコピー)。モデルは `data/Enemy/EnemyGun.mv1`(`AsyncData::EnemyGunnerModel`)。vcxproj/filters に登録。
  - 部位破壊で落とすパーツのモデルが無いので、パーツ関係(Z/Xのデバッグ部位破壊も)は外した。`OnHeadBreak` はフラグを立てるだけ。
  - Q で `EnemyGunnerAttack.csv` とステータスを読み直す。
- CSV: `data/Enemy/EnemyGunnerAnim.csv`(Rifle系のアニメを割り当て)、`EnemyGunnerAttack.csv`(仮の「銃床打ち」1行、Rifle Punch。値は適当)、
  `EnemyStatus.csv` に `Gunner` 行(Swordmanの値をもとに HP600、leftArmFrame=16、headFrame=40)。
- `EnemyType::Gunner` / 配置CSVの type `Gunner`。`DataManager::LoadRawCsv` を作り、Swordman と Gunner の攻撃CSVの読み込みを共通にした。
- 確認用に `Enemies003.csv` の最初の3体(フェーズ1・A2)を Gunner にした。Unityの `EnemySpawnType` にも Gunner を追加
  (**Unityから配置を書き出し直すと Swordman に戻る**ので、Unity側のその3体も Gunner にしておくこと)。
- 撃つ処理はまだ無い(近接の Swordman と同じ動き)。MSBuild(Debug x64)でビルドは通った。**ゲームでの確認はまだ**。
- 銃: `Character/Enemy/EnemyGunnerWeapon.h/.cpp`(PlayerWeapon と同じ作り)。`data/Enemy/EnemyGun/AK74.mv1`(`AsyncData::EnemyGunnerWeaponModel`)を
  右手(`mixamorig:RightHand`)の行列に合わせる。EnemyGunner の Init で生成、Update の最後で更新、Draw で描画(血殺中は黒)、SetOpacity で一緒に消える。
  手元の位置・回転は Rifle Idle の姿勢で計算して合わせた(銃口=右手→左手の向き、握り=手首と人差し指・中指の付け根の中間)。
  走り・歩きでも構えた形になる。Gunplay(銃を回す)や Rifle Punch では左手が離れる。
- 部位破壊: Swordman と同じ処理(Z/Xのデバッグ部位破壊も)。頭は Swordman と同じ `Part/Swordman/Head.mv1`(`EnemyPartHeadModel`)。
  左腕は `data/Enemy/Part/Gunner/LeftArm.mv1`(`EnemyGunnerPartLeftArmModel`)。Swordman の LeftArm.mv1 から盾のメッシュを外したもの。
  - 作り方: DxLib で元の mv1 の腕メッシュ(mesh 1)を参照メッシュで取り出し(フレームの変換込み)、`LeftArm.x` に書いて読み直し MV1SaveModelToMV1File。
    テクスチャは同じフォルダの Meshy_AI_〜.png(元の mv1 が実際に使っている白青のもの)。LeftArm.x は元データとして残してある。
  - フレームの変換を頂点に焼き込んだので、`leftArmModelScale`(0.01)は Swordman と同じ値のまま。
  - 元の LeftArm.fbx はメッシュ名が逆(`Helmet.001` が盾、`Sword` が腕)。

### 2026-10-18 バズーカの敵(EnemyBazooka)
- EnemyGunner と全く同じ作り。`Character/Enemy/EnemyBazooka.h/.cpp`・`EnemyBazookaWeapon.h/.cpp`(Gunner のファイルの名前を置き換えたもの)。
  体のモデル(`EnemyGunnerModel`)・盾なしの左腕(`EnemyGunnerPartLeftArmModel`)・頭はガンナーと共有。武器だけ RPG7(`AsyncData::EnemyBazookaWeaponModel`)。
- CSV: `EnemyBazookaAnim.csv` / `EnemyBazookaAttack.csv`(Gunner のコピー)、`EnemyStatus.csv` の `Bazooka` 行(Gunner と同じ値)。type は `Bazooka`(Unity の EnemySpawnType にも追加)。
- 確認用に `Enemies003.csv` の4・5体目(フェーズ1・A3)を Bazooka にした。
- RPG7 のモデル: `data/Enemy/EnemyBazooka/RPG7.mv1`(元は `Desktop/GunFBX/Gun/RPG7.fbx`)。
  - DxLib は FBX を読めないので、Blender で .x に書き出して(スクリプトは scratchpad の fbx2x.py)DxLib で読み直して mv1 に保存した。`RPG7.x` は元データとして残してある。
  - 軸はビューアの変換と同じ(x=x, y=Blenderのz, z=Blenderのy)。原点は引き金。AK74 と同じく +Z が前(弾頭)、+Y が上。
  - RPG7.fbx は AK74.fbx の10倍の大きさで作られていたので、倍率は ×10(AK74 は ×100)。全長は弾頭込みで約127。
  - 弾頭は `Rocket`、発射筒は `Launcher` という別のフレームにしてある(撃ったときに弾頭だけ消す用)。
  - 手元の値はガンナーと同じ(銃のモデルの向きをそろえたので同じ値で合う)。銃のアニメのままなので、肩に担がずライフルと同じ持ち方。
- MSBuild(Debug x64)でビルドは通った。**ゲームでの確認はまだ**。

### 2026-10-19 暗殺・確殺の距離制限
- `LockOnManager.cpp` 先頭に `kAssasinRange` / `kPartBrokenRange`(どちらも400・仮)と `kExecuteReleaseMargin`(50)。
- `TryAssasinTarget` / `TryPartBrokenTarget`: 探す範囲を `範囲 * i / kLockOnCheckNum`(400なら133→266→400)にした(前はロックオンと共通の300×i、最大900)。
- `CheckAssasinTarget` / `CheckPartBrokenTarget`: 外す距離を `kLockOnMaxDistance`(10000)から `範囲 + kExecuteReleaseMargin` にした。
- デバッグ表示 `LockOnManager::DebugDraw()`(SceneMain の `#ifdef _DEBUG` で呼ぶ): プレイヤーの足元に円(暗殺=紫、確殺=赤。明るい=入る距離、暗い=外れる距離)、
  対象の頭の上に球(暗殺=紫、確殺=赤。確殺の球は少し上)。範囲が同じ値だと円は重なる。
- MSBuild(Debug x64)でビルドは通った。ゲームでの確認はまだ。

### 2026-10-19 確殺・暗殺で頭を切ったときに血を出す
- `EnemyBase::PlayBlood(effect, pos)`: `PlayBloodSplash` から再生部分を切り出したもの(+Z をプレイヤー→敵の向き、スケール20)。再生ハンドルを返す。
- `EnemyBase::PlayHeadBreakBlood()`: 首の付け根(`m_status.headFrame` の位置)から `BloodSplash_B`(真上に噴き上がる)を出す。
- `OnHeadBreak()` を呼んでいる3か所(`EnemyPartBrokenKilled` のShort/Long、`EnemyAssasined`)の直後で呼ぶ。暗殺でも出る。
- 斬るフレームと頭が飛ぶフレームがずれて見えたら、血用のフレームを別に持つ(`m_anim.IsAnimFrameOver` で判定)。
- MSBuild(Debug x64)でビルドは通った。ゲームでの確認はまだ。

### 2026-10-19 鴉状態(m_isRaven)を削除
- `Player::m_isRaven` / `GetIsRaven` と、鴉の羽(`m_wingModelHandle` / `WingUpdate` / `kWingScale` / `kWingOffset`)を削除。
  Idle/Move/FastRun の「LB を押している間は鴉状態」も消した(LB は今は何もしない)。
- `AttackCol::PlayerGaugeUp` は鴉状態の代わりに `m_attackData->attackType`(SkillAttack / GuardBreakAttack)でスキル攻撃を判別する。ゲージの増え方は前と同じ。
- `AsyncData::PlayerWingModel` の読み込み・解放(System)は残っている。要らなければ消す。
- MSBuild(Debug x64)でビルドは通った。

### 2026-10-19 血殺の発動をスキル1・2の最後の一撃に限定
- `AttackData` に `isLastHit` / `comboIndex` を追加。`CreateAttackCol` で comboIndex、`UpdateAttackWindow` の新しい区間で `SetIsLastHit(最後の区間か)`(単発も true)。
- `AttackCol` の血殺条件: `GetIsUltimating() && isLastHit && comboIndex が SkillAttack1/AirSkillAttack1/SkillAttack2`。attackType は見なくなった。
- 同じ if の中にある被ダメージのエフェクトの向きの処理も、最後の一撃のときだけになる(今はエフェクトがコメントアウトされている)。
- MSBuild(Debug x64)でビルドは通った。ゲームでの確認はまだ。
- (追記) スキル3の着地の衝撃(`m_burstAttackCol`)でも血殺。`AttackType` に `ImpactAttack`(5) / `ImpactSkillAttack`(6) を追加し、
  `InpuctAttackSetUp` で今の段の attackType が SkillAttack なら ImpactSkillAttack、それ以外(空中強攻撃の着地)は ImpactAttack。comboIndex・isLastHit=true も入れる。
  前は None だったが、敵側の attackType の判定(弱でガード・スキルでガードしない等)はどちらにも当たらないので挙動は同じ。

### 2026-10-20 ボス(BossEnemyPirate)
- `Character/Enemy/BossEnemyPirate.h/.cpp`(EnemySwordman のコピー、名前だけ置き換え)。vcxproj/filters に登録。
  - モデル: `data/Enemy/BossPirate/BossPirate.mv1`(既にあった `AsyncData::BossModel` で読み込む)。UE の骨格(腰=`pelvis`、左腕=38 `upperarm_l`、頭=78 `head`)。テクスチャ無し。
  - 部位破壊で落ちるパーツは Swordman のもの(盾付きの腕・ヘルメット)を仮で使っている。
  - 大きさ: `CharacterBase::m_modelScale`(新規、標準1.0)を `UpdateAngleAndPos` で掛ける。ボスは `kModelScale`=1.3(身長 約187→243)。
- CSV: `BossEnemyPirateAnim.csv`(Mixamo名の9個だけ別名。残りは Swordman と同じ名前)、`BossEnemyPirateAttack.csv`(Swordman のコピー)、
  `EnemyStatus.csv` の `BossEnemyPirate` 行(HP3000、当たり判定を約1.5倍、視界1000)。`EnemyType::BossEnemyPirate` / 配置の type `BossEnemyPirate`。
- 配置: `Enemies003.csv` 最後の行。ボス広場の台の上(Unity の Boss マーカー 0,-11.7,315m → 0,-1170,31500)、180度(-Z、来る方を向く)、phase7、Idle、group `Boss`。
  **Unity から配置を書き出し直すと消える**ので、Unity の EnemySpawnType にも追加すること。
- フェーズ: `5 AllDead→6`、`6 EnterArea(Area_Boss)→7 / BossAppear`、`7 AllDead→-1 / GameClear`(イベントの中身はまだ空)。
  `Area_Boss`(0,-1100,29800 / 2400,300,500): 坂を下りきった先、広場の入口。
- MSBuild(Debug x64)でビルドは通った。**ゲームでの確認はまだ**(首の向きの処理が UE の骨格で変に回らないか、攻撃の距離・判定が大きさに合うか)。
- (追記) テクスチャ: Unity の `Desktop/programm/ninja_motion/Assets/Pirate/Textures` の Albedo(4096の TGA)を 2048 の PNG にして `data/Enemy/BossPirate/Texture/` に置き、
  `BossPirate.mv1` に貼って上書き保存した(DxLib の MV1AddTexture → MV1SetMaterialDifMapTexture → MV1SaveModelToMV1File。元の mv1 は git にある)。
  - 割り当ては Unity のプレハブ `Pirate_Full` と同じ: 体(Body_01)・服(Cloth)・小物(Details_Weapons)・髭(Hair_01)。服と髭はアルファテスト(>128)。ディフューズ色は 1.0 にした。
  - 法線・AO・メタリックは使っていない。体・髭の色違い(_02/_03)も未使用。
- (追記) デバッグ: **F4でボスの一つ手前のフェーズへ飛ぶ**(Debug ビルドのみ。`SceneMain::NormalUpdate`)。
  `PhaseManager::DebugSkipToBossPrevPhase()`: 配置CSVでボスのいるフェーズを探し、そこへ進む行の from へ `ChangePhase`(event は None)。
  `EnemyManager::DebugClearEnemies()` で敵・死体を全部消す。その行が EnterArea なら、プレイヤーをエリアの手前(-Z側に halfZ+300、高さは箱の中心)へ移して速度を0にする。
  ゲームでの確認はまだ(カメラが遅れて追いかけないか)。

### 2026-10-20 スキル血殺用のカメラ(SkillKessatuCamera)
- `Camera/CameraState/SkillKessatuCamera.h/.cpp`(UltCameraState のコピー、名前だけ置き換え)。vcxproj/filters に登録。
  `CameraStateName::SkillKessatuCamera` / `CameraStateBase::Type::SkillKessatuCamera`(19)。
- `AttackCol` のカメラ移行: `isUltimating`(スキル1・2の最後の一撃/スキル3の着地)なら SkillKessatuCamera、それ以外(UltAttack)は UltCamera。
- コンパイルは通った(リンクはゲーム起動中で未確認)。ゲームでの確認はまだ。
- (追記) 長さの定数も分けた(`AttackCol.cpp` 先頭): `kSkillKessatuFrame`(演出の長さ) / `kSkillKessatuSlowFrame`(スローの長さ) / `kSkillKessatuTimeScaleRate`。
  初期値は必殺技と同じ(120 / 120 / 0.1)。`SetUltStart` も分岐の中に入れた。
  - 注意: 演出の長さ(`m_ultCount`)は `BattleManager::Update` でタイムスケールを掛けて減るので、スロー中はほぼ減らない。
    今の値だと演出は実フレームで約228F(スロー120F + 等速108F)。カメラ・フォグ・黒い敵・UIは演出の長さに従う。
- MSBuild(Debug x64)でビルドは通った。

### 2026-10-20 m_isPlayerFound の初期値を true に
- `EnemyBase::m_isPlayerFound` の初期値を true にし、`SetIsPlayerFound()` を追加。
- `EnemyManager::CreateEnemy` で Patrol / Watch の配置のときだけ false にする(デバッグ用の `SpawnEnemy` も false)。Idle 配置の敵は最初から発見済み(暗殺できない)。
- 配置の初期状態 `Guard` を `Watch` に改名(ガードのStateと紛らわしいため)。`SetGuardPoint` → `SetWatchPoint`、配置CSVの文字列も `Watch`(Enemies003.csv / TestStage/Stage003.csv)。
  **Unity の書き出し側も `Watch` に直すこと**(`Guard` のままだと読み込みでその行が飛ばされる)。
- ビルドはまだ。

### 2026-10-20 空中暗殺(PlayerStateAirAssasin / EnemyAirAssasined)
- `PlayerStateAssasin` / `EnemyAssasined` のコピー。アニメだけ変更: プレイヤー `Assasin02`、敵 `fromAvobeForwardVictim`。vcxproj/filters・Player.h・EnemyBase.h(include/friend)に登録。
  - 4段階(プレイヤー・敵とも同じフレームで進む。各定数は .cpp 先頭、敵側の値はプレイヤーと合わせる):
    Approach(11F、敵の手前50へlerp) → Move(25F、2人とも水平に速度8で移動) → Execute(敵は頭破壊＋血、プレイヤーは止まって25F) → End(アニメ終了で終わり)。
  - フレームはタイムスケールを掛けたゲームのフレーム(アニメのフレームではない)。カメラは Approach → Move で AssasinCamera に切り替え。
- `EnemyBase::OnAirAssasined()`(OnAssasined と同じく処刑済みにして EnemyAirAssasined へ)。
- 入口: `PlayerStateJump` / `PlayerStateFall` で `Y && CanAssasin()`(空中攻撃より前)。
- 対象は `m_assasinTarget` を共通で使う。`LockOnManager` で、プレイヤーが空中(`!IsFloor()`)なら範囲を `kAirAssasinRange`(800・3D距離)にする(探す・外す・デバッグの円)。
  見つかっている敵・空中の敵を外す条件は地上と同じ。着地すると地上の範囲(400+50)で外れる。
- MSBuild(Debug x64)でビルドは通った。ゲームでの確認はまだ。
- (追記) 空中暗殺用のカメラ `Camera/CameraState/Assasin/AirAssasinCamera`(`AirAssasinCameraState`) / `AirAssasinCameraStart` を追加(AssasinCamera / AssasinCameraStart のコピー、名前だけ置き換え)。
  `CameraStateName::AirAssasinCamera / AirAssasinCameraStart`、`Type` 20 / 21。vcxproj/filters に登録。
- (追記) `PlayerStateAirAssasin::Enter` で `AirAssasinCameraStart` に切り替える。中身を UltCamera 風に変更:
  - 位置: 敵→プレイヤーの延長線から5度、Enter時のカメラに近いほうへずらす。水平距離300(PlayerFollowは350)、高さ250。注視点はプレイヤーから敵側へ100・高さ100。
  - 視野角: 60°→40°へ45Fでだんだん狭くする(EaseOut、タイムスケール込み)。戻し方は下の「視野角をカメラの状態として扱う」。
  - 遷移は地上の暗殺と同じ: `PlayerStateAirAssasin` の Enter で Start、Approach→Move で `AirAssasinCamera`(Startからは上書きブレンドでプレイヤー中心の Slerp・EaseOutBack 40F)、
    Start 自身のタイマーでの遷移はコメントアウト。
  - `AirAssasinCamera` の中身は PartBrokenShortCameraEnd と同じ: プレイヤーの向き(`GetTargetVec`)の後ろ、PlayerFollowCamera の初期値(距離350・縦 π/10・注視点の高さ150)へ向かい、
    ブレンドが終わったら `PlayerFollowCamera`。Exit で `m_goalAngleH/V` を渡し、上書きブレンドは None。前の中身(敵側から見上げる・距離を縮める)は消した。
  - Start にいるのは Approach の間だけ(11F)なので、視野角は 40° まで狭まりきらない。狭めきりたいなら `kZoomFrame` を短くする。
  - MSBuild(Debug x64)でビルドは通った。ゲームでの確認はまだ。

### 2026-10-20 視野角をカメラの状態として扱う
- `CameraStateBase` に `m_fov / m_startFov / m_goalFov`(初期値 `kDefaultFov` = 60°)。演出したいカメラは `m_goalFov` を変えるだけ。`GetFov()` はブレンドが終わっていれば目標値を返す。
- 引き継ぎ: `CameraData::fov`。`CameraManager::ChangeState` で前のカメラの `GetFov()` を詰め、`SetStartFov(data.fov)` を **Enter の前に**呼ぶ。
- ブレンド: `UpdateBlend` で位置と同じ t を使い、`BlendSetting::fovEasingMode / fovEasingPower`(最後に追加、初期値 EaseOut・2.0)で補間する。
  カット切り替え(`m_activeBlend.mode == None`)のときはすぐ目標値。使われる設定は位置と同じ(新しいカメラの GetBlendSetting か、前のカメラの GetOverrideBlendSetting)。
- 反映: `CameraManager::Update` / `ApplyCameraSettings` で `SetupCamera_Perspective(GetFov())`。
  フォトモード(ステージ編集中も)・Override Camera は Camera Debug ウィンドウの `FOV (deg)`(`imguiApp::GetOverrideCameraFov`、10〜120°、Reset FOV で60°)。カメラアニメーターは `kDefaultFov`。
  Camera Debug には今の視野角(`Current FOV`、DxLib の GetCameraFov)も出す。
- 各カメラの `SetupCamera_Perspective` と `kCameraViewAngle` は消した。**新しいカメラでも SetupCamera_Perspective を呼ばないこと**。ニア・ファー(`SetCameraNearFar`)は各カメラのまま。
  `SceneMain` の初期化と、古い `Camera.cpp` の SetupCamera_Perspective は残っている(CameraManager が毎フレーム上書きする)。
- AirAssasinCameraStart: 視野角はブレンド設定だけで変える。Enter で `m_goalFov` = 40°。
  60°→40° は Start の `GetBlendSetting`(30F、`kFovEasingMode/Power`)、40°→60° は Start の `GetOverrideBlendSetting`(40F、`kNextFovEasingMode/Power`)。どちらも初期値 EaseOut・2.0。
  長さは `kFovDuration`(45F) / `kNextFovDuration`(40F)。ブレンドはタイムスケールに関係なく実フレームで進む。
- `BlendSetting::fovDuration`(負の値なら duration と同じ。`GetFovDuration()`)。視野角だけ長さを変えられる。
  `IsBlending()` は duration と fovDuration の長いほうまで true(視野角のほうが長いと、位置は着いていてもブレンド中扱い。ブレンドが終わったら次へ移るカメラはその分遅れる)。
  コンパイルは通った(ゲーム起動中でリンクは未確認)。
- MSBuild(Debug x64)でビルドは通った。ゲームでの確認はまだ(空中暗殺の後のカクつきが消えたか)。

### 2026-10-22 FOVパンチ
- `CameraManager::StartFovPunch(angleDeg, time)`(+で広げる、-で狭める) / `FovPunchUpdate()`(今フレームのずれ、ラジアン)。
  - 入りは `kFovPunchInFrame`(2F)で最大へ、戻りは EaseOut(`kFovPunchOutPower`)で0へ。**実フレーム**で進む(ヒットストップ・スロー中も止まらない)。
  - 今のずれより弱いパンチは無視(多段ヒットで強くなりすぎないように)。
  - クールタイム `kFovPunchCoolTime`(20F、実フレーム)。受け付けたときだけ入り、その間は強さに関係なく全部無視。`FovPunchUpdate` の先頭で減らす。
- `Update` で `m_renderFov = GetFov() + FovPunchUpdate()` を1回だけ計算し、`ApplyCameraSettings` は `m_renderFov` を使う(位置の `m_renderPos` と同じ)。
- 呼び出し: `AttackCol` のカメラシェイクと同じ場所(最初に当たったとき・必殺技以外)。`kFovPunchAngle`(4°) / `kFovPunchTime`(14F)。
- MSBuild(Debug x64)でビルドは通った。ゲームでの確認はまだ。

### 2026-10-22 カメラとステージの当たり判定(案A: 線分だけ)
- `CameraManager::FixStageCollision(pos, target)`: 注視点→カメラに `MV1CollCheck_Line`(ステージモデル)。当たったら当たった点から `kCollisionMargin`(20)手前に寄せる(最短 `kCollisionMinDist` 30)。
  - 寄るときはすぐ、離れるときは `kCollisionReturnRate`(0.1/F)で戻る。補正後の距離は `m_collisionDist`(-1=補正なし)。
  - Stateの `m_pos` は書き換えず、描画用の `m_renderPos` だけ補正。シェイクは補正の後に足す。
- 対象は PlayerCamera / LockOnCamera / BattleSmoothCamera(`CameraManager::IsStageCollisionCamera()`、今のステートの種類を見る)。演出カメラ・フォトモードは判定しない。
  - 対象のカメラ→演出カメラに切り替わった瞬間は補正が消えるので、壁ぎわだと一瞬飛ぶかも。
- `CameraManager::Init` の stage 引数(今まで使っていなかった)を `m_stage` に入れるようにした。
- 線分なので太さが無い(壁ぎわでニアクリップが壁にめり込む・細い隙間を抜ける)。気になったら案B(球の二分探索)にする。設計の案は会話の中だけ。
- MSBuild(Debug x64)でビルドは通った。**ゲームでの確認はまだ**。

### 2026-10-22 攻撃・演出中に縁から落ちないようにする(落下禁止)
- `Collider::SetPreventFall(bool)` / `m_preventFall`。立っている間は、`CollisionManager::PreventFall()` が毎フレーム縁で水平速度を止める。
  - 場所: `Update()` の押し戻しループの後、`SnapToGround()` の前。
  - `HasFloorAt()`: 移動先の足元から真下に `MV1CollCheck_Line`(長さは SnapToGround と同じ)。床(法線 y>=0.5)が無ければ false。
  - X→Z の順に1軸ずつ試すので、縁では辺に沿って滑り、角では止まる。空中(`m_wasFloor` が false)は対象外。
- オンにしているステート(Enter で true、Exit で false): PlayerStateAttack / DashAttack / SkillAttack / GuardBreakAttack / Assasin / PartBrokenKill / Dodge / JustDodge。
  必殺技(Ult)・被弾・弾かれは対象外(落ちる)。
- 敵: EnemyPatrol / Chase / Caution / Back / Attack。止まっているステート(Idle / AttackPre / AttackEnd)と被弾系は対象外。
- 足の中心で判定しているので、半分くらいはみ出して止まる。気になったら `moveVec` に進む向きへ半径分を足す。
- MSBuild(Debug x64)でビルドは通った。**ゲームでの確認はまだ**。

### 2026-10-22 BattleSmoothCamera から戻る条件を追加
- 問題: カメラの向きが毎フレーム「敵→プレイヤー」にくっついていて、移動はカメラ基準なので、歩くとカメラが回って移動が引っ張られる。空中の敵が真上近くにいると向きが暴れる。
- `BattleSmoothCamera::IsExitCondition()`: 右スティックに加えて、次のどれかで PlayerFollowCamera に戻る(定数は .cpp 先頭)。
  - Move / FastRun が `kExitMoveFrame`(30F、実フレーム)続いた(`Player::IsMoveState()` を追加)。Idle で止まっているだけなら戻らない
  - 敵との水平距離が `kExitDistance`(800)より遠い
  - 敵が空中で、水平距離が `kExitNearDistance`(100)より近い
- また攻撃が当たれば `OnPlayerAttackHit` で入り直す。戻るときがカクつくなら `GetOverrideBlendSetting` を足す。
- 案2(向きの更新を緩める)・案3(スティックを倒している間は入力の基準の向きを固定)はやっていない。
- MSBuild(Debug x64)でビルドは通った。**ゲームでの確認はまだ**。

### 2026-10-24 ボスの背中の腕(BossArm) Step1: 背中に付けて描くだけ
- ボスの設計(会話で決めた方針): 妖怪の四本腕。上の2本=本体の腕、**背中の2本=別モデルの `BossArm`(EnemyBase 継承)**。
  腕を EnemyBase にするのは、ガードブレイク→打ち上げ→空中コンボ・ロックオン・吸い寄せ・被弾処理を敵と同じに使うため。
  打ち上げは「腕の RigidBody=手の位置として物理で飛ばし、肩から腕の長さで制限、モデルは手の方を向ける」予定(Step2)。
- `Character/Enemy/BossArm.h/.cpp` を追加し、vcxproj/filters に登録。左右2本(`BossArm::Side`)。
  - モデルは仮でガンナーの盾なしの左腕(`EnemyGunnerPartLeftArmModel`、右も同じモデル)。骨・アニメ無し。当たり判定・ステートもまだ無い(CollisionManager に登録されない)。
  - 位置: Draw で「ボスの体の向き(MV1GetMatrix の回転だけ)＋付け根フレームの位置」×ずらし。ずらしの軸はボスのモデルの軸。背骨の曲がりには追従しない。
  - 付け根のフレームは `spine_03 → spine_05 → spine_02 → spine_01` の順に探し、無ければ0(BossPirate.mv1 のフレーム名はまだ確認していない)。
  - ボスが消えたら `m_isVanished` を立てて EnemyManager に消してもらう。ボスの `SetOpacity` で腕も消える。
- `EnemyBase::CreateChildEnemies()`(標準は空)。ボスが上書きして腕を作って Init し、weak_ptr を持つ。
  `EnemyManager::StartPhase` でボスの直後に `m_enemies` に追加(ボスの後に更新される)。`m_phaseEnemies` には入れない。
- `EnemyBase::IsTargetable()`(標準 true、腕は false)。`LockOnManager::CollectEnemiesRange`・`PlayerStateAttack` の2か所・`PlayerStateAttackBase` で見る。
- **調整**: ボスの `DebugDraw`(F3 表示中＋F2 の ImGui 表示中)で「Boss Arm Editor」。腕ごとに Root Frame(番号とフレーム名)・Pos・Rot・Scale。
  「Mirror Left -> Right」で左の値を左右反転して右へ。「Copy Constants」でクリップボードに定数の形で出るので、`BossArm.cpp` 先頭の定数(左腕の値)に貼る。右腕はコンストラクタで左を反転して作る。
  F3 中は付け根に緑の球と「BossArm L/R」。
- (追記) 右腕は左腕のモデルを `CalcArmMatrix` のスケールXをマイナスにして鏡写しにする(ずらしの反転だけでは形が左腕のままだった)。
  面の向きが逆になるので、右腕だけ全メッシュを `DX_CULLING_RIGHT` にしている。本物の左右の腕モデルができたらこの反転は外す。
- MSBuild(Debug x64)でビルドは通った。**ゲームでの確認はまだ**(F4 でボスの手前へ)。

### 2026-10-24 ボスの腕のモデル(ボスから切り出し)とアニメ
- **モデル**: `data/Enemy/BossPirate/BossArmL.mv1` / `BossArmR.mv1`(`AsyncData::BossArmLModel / BossArmRModel`)。ボスの mv1 から clavicle_l / clavicle_r 以下の腕だけを切り出したもの。
  - 作り方: `tools/BossArmExtract/`(extract.cpp・verify.cpp・build.bat。DxLib のコンソールなしツール)。`extract.exe ボス.mv1 出力フォルダ l|r 0.5`。
    各骨を少し平行移動して参照メッシュの頂点がどれだけついてくるかでウェイトを求め、clavicle 以下のウェイトが3頂点とも0.5以上の三角形だけ残す。
    骨の階層・行列・テクスチャ(`Texture/〜.png`)・アルファテストはボスと同じにして .x に書き、DxLib で読み直して mv1 に保存。.x は保存していない(ツールで作り直せる)。
  - **フレームはボスの87個全部を同じ順番で持つ**(メッシュは腕だけ。Pirate_Body フレームに入れている)。
    骨の名前だけ合わせた腕のモデルに `MV1AttachAnim(腕, 番号, ボス, TRUE)`(名前で当てる)をしても動かなかったため、フレーム番号で当てる(`FALSE`)ようにした。
  - Pirate.FBX(Unity の Assets/Pirate/Mesh)は DxLib で読めなかった(-1)。Blender(Steam 版 5.2.3)は使っていない。
- **Animation**: `SetAnimSourceModel(handle)` を追加(-1 なら今まで通り自分のモデル)。設定すると、アニメ番号・総フレームはそのモデルから取り、
  アタッチは `MV1AttachAnim(model, no, src, FALSE)`(`AttachAnim()`)。プレイヤー・普通の敵は変化なし。
- **BossArm** をこのモデルに差し替え(仮のガンナーの腕・右腕の反転・カリング変更は削除)。
  - 描画: モデル全体はボスと同じ行列、腕のモデルの `spine_03` だけ `MV1SetFrameUserLocalWorldMatrix` で「ボスの付け根フレーム(spine_03)＋ずらし」に上書き。鎖骨から先はアニメで動く。背骨の曲がりにもついてくる。
  - ずらしは付け根を中心に、ボスの体の軸で 大きさ→回転→移動。**全部0・倍率1でボスの腕にぴったり重なる**(定数をこの値に戻した。前の仮モデル用の値は使えない)。
  - アニメ名はボスのアニメCSV。`EnemyIdle` に入れ、`m_status.idleTime = FLT_MAX` と `NextAfterIdle / NextAfterRecover`→Idle で歩き出さない。
  - ImGui の Boss Arm Editor に Anim(ボスのアニメ一覧)・Loop・Play・Idle(Idle に戻す)・今のフレームを追加。F3 中の文字にステート名。
- MSBuild(Debug x64)でビルド・リンクは通った。ツールの画像で、ボスと同じアニメを当てた腕がボスの腕にぴったり重なること、背骨の上書きで腕がついてくることは確認。**ゲームでの確認はまだ**。
- (追記) 腕のアニメ名の割り当てを `data/Enemy/BossArmAnim.csv` に分けた(最初はボスの `BossEnemyPirateAnim.csv` のコピー)。
  `DataManager::GetBossArmAnimData()`、BossArm のコンストラクタで使う。**animName はボスのモデル(BossPirate.mv1)にあるアニメ名**にすること(腕はボスのアニメを借りるため)。
  敵のステートが使う key(Idle / Hit / BlockLoop など)は消さないこと。起動時に1回読むだけ(Q では読み直さない)。

### 2026-10-24 一時的な上からのライト(TempTopLight)
- ゲーム内が暗くて見づらいので、真上から照らすディレクショナルライトを足した。`Render/TempTopLight.h/.cpp`(vcxproj/filters に登録)。
  - SceneMain のメンバー `m_tempTopLight`、`SceneMain::Init` の最初のライト作成の直後で `Init()`。解放はデストラクタ。
  - 値は .cpp 先頭: 向き(0,-1,0)、ディフューズ0.6、スペキュラ0、アンビエント0.25。
- **オフ**: `TempTopLight.h` の `#define TEMP_TOP_LIGHT_ENABLE 1` を 0。**完全に消す**: ファイル2つを削除して `[TempTopLight]` で検索した行を消す(SceneMain.h 2行・SceneMain.cpp 1行)＋ vcxproj/filters。
- MSBuild(Debug x64)でビルドは通った。ゲームでの明るさの確認はまだ。

### 2026-10-24 第一ラウンドのボス(BossEnemyPirateR0)
- 方針: ボス戦は2ラウンド。**第一ラウンド = `BossEnemyPirateR0`(腕なしの海賊剣士)**、**第二ラウンド = `BossEnemyPirate`(背中の腕 BossArm あり)**。
  切り替えはフェーズで行う予定(R0 が AllDead → 変身の演出イベント → 第二ラウンドを出す)。
- `Character/Enemy/BossEnemyPirateR0.h/.cpp`: BossEnemyPirate のコピーから、背中の腕(CreateChildEnemies・Boss Arm Editor の DebugDraw・SetOpacity の腕・メンバー)を外したもの。vcxproj/filters に登録。
  - ステータス(EnemyStatus.csv の `BossEnemyPirate` 行)・攻撃CSV・アニメCSV・Q の読み直しは**第二ラウンドと共有**。分けたくなったら行・ファイルを足して差し替える。
- `EnemyType::BossEnemyPirateR0` / 配置CSVの type `BossEnemyPirateR0`(`StringToEnemyType`、`EnemyManager::CreateEnemy`)。Unity の EnemySpawnType にも足すこと。
- F4(`PhaseManager::DebugSkipToBossPrevPhase`)は、BossEnemyPirate / R0 のうちフェーズ番号が小さいほうの手前へ飛ぶようにした。
- MSBuild(Debug x64)でビルドは通った。
- (追記) 配置: `Enemies003.csv` でフェーズ7に `BossEnemyPirateR0`、フェーズ8に `BossEnemyPirate`(どちらも 0,-1170,31500・180度・Idle・group Boss)。
  遷移 `PhaseStage003.csv`: `7 AllDead→8 / None`、`8 AllDead→-1 / GameClear`。**Unity から配置を書き出し直すと消える**。
  - R0 の死体が同じ場所に残ったまま第二ラウンドが出る(死体は上限5体まで残る)。変身の演出を作るときに、R0 を消す(StartVanish)か隠す処理を入れること。ゲームでの確認はまだ。

### 2026-10-24 Character/Enemy を敵ごとのフォルダに整理
- **これより前のログに出てくる敵のファイルのパスは整理前のもの**。今の構成(「敵の名前/」に本体、「敵の名前/Part/」に部位・武器):
  - `Character/Enemy/` 直下: EnemyBase, EnemyManager, EnemyPart(全敵共通)と `State/`(変更なし)
  - `Swordman/` EnemySwordman
  - `Gunner/` EnemyGunner、`Gunner/Part/` EnemyGunnerWeapon
  - `Bazooka/` EnemyBazooka、`Bazooka/Part/` EnemyBazookaWeapon
  - `BossPirate/` BossEnemyPirate(第二ラウンド), BossEnemyPirateR0(第一ラウンド)、`BossPirate/Part/` BossArm
- include はプロジェクト基準に直した(例 `"Character/Enemy/BossPirate/Part/BossArm.h"`、`"Character/Enemy/EnemyBase.h"`)。同じフォルダはファイル名だけ。
  移したファイルの `../../Math/〜` `../../DataLoader/〜` も `Math/〜` `DataLoader/〜` にした。EnemyManager.cpp・SceneMain.cpp の include も変更。
- vcxproj/filters のパスを変更(filters のフィルタ名は今まで通り「ソース ファイル」「ヘッダー ファイル」)。MSBuild(Debug x64)でビルドは通った。
- **新しい敵を足すときも、このフォルダ分けに合わせる**。

### 2026-10-24 海賊のボスに剣(カトラス)を持たせた
- モデル: `data/Enemy/BossPirate/PirateSword.mv1`(`AsyncData::BossPirateSwordModel`)。元は Unity の `Assets/Pirate/Mesh/Pirate_Sword.FBX`。
  - Blender(Steam 版)で .x に書き出し(`tools/PirateSword/sword2x.py`。ボスの mv1 と同じ軸 x=x, y=Blenderのz, z=Blenderのy、×100 で cm。原点は FBX のまま=握り)、DxLib で読み直して mv1 に保存(`tools/PirateSword/sword.cpp`)。全長約106、刃は +Y。
  - テクスチャは **`Texture/PirateSword_Albedo.png`(剣専用、アルファなしの RGB)**。`Pirate_Details_Albedo.png` はアルファが全部0(Unity の滑らかさ)で、.x から読むと半透明扱いになって剣が見えなくなったため、RGB だけ写したコピーを作った。
- `Character/Enemy/BossPirate/Part/BossPirateWeapon.h/.cpp`(EnemyGunnerWeapon と同じ作り)。持ち主は**モデルのハンドル**で受け取る(第一・第二ラウンドの両方で使うため)。vcxproj/filters に登録。
  - 右手 `hand_r` の行列 × ずらし。値は .cpp 先頭。Tポーズで「刃が前、護拳が指の側、握りが手のひら」になるようにツールで計算した(オフセット -6.12,-3.64,0.05 / 回転 -99.73,4.00,-92.40)。Idle・攻撃・ガードの画像で確認済み。
- BossEnemyPirate / BossEnemyPirateR0 の両方: Init の最後で生成、Update の最後(アニメ・首の後)で `Update`、Draw で描画(血殺中は黒)、SetOpacity で一緒に消える。
- ボスのモデルには元から腰の剣(フレーム `Pirate_Sword_In_Belt`)があるので、今は腰と手に1本ずつ見える。消すなら `MV1SetFrameVisible`。
- MSBuild(Debug x64)でビルドは通った。ゲームでの確認はまだ。

### 2026-10-24 敵のアニメCSVに animSpeed(再生速度)
- 敵のアニメCSV 5つ(EnemySwordman / EnemyGunner / EnemyBazooka / BossEnemyPirate / BossArm の `〜Anim.csv`)を `key,animName,animSpeed` にした。最初は全部 1.0。
  - 3列目は省略・空欄なら 1.0(プレイヤーのアニメCSVは2列のままで変化なし)。数字以外を書くと `std::stof` の例外で止まる。
- (変更後の作り)Animation で自動で掛けるのはやめて、**プレイヤーと同じく ChangeAnim の引数で速度を渡す**形にした。
  - 読み込み: `DataManager::LoadAnimData` で `AnimData::animSpeeds`(**キーは key**。GetAnimName と同じ)に入れる。
  - `CharacterBase::m_animSpeeds` / `GetAnimSpeed(key)`(無ければ1.0)。各敵のコンストラクタ(`m_animNames` の直後)と BossArm、ボスの I キーの読み直しで `m_animSpeeds` を入れる。
  - 各ステートの ChangeAnim の timescale に `owner->GetAnimSpeed("Idle")` などを渡す。**もともと速度を書いていた所は掛け算**(例 `0.5f * owner->GetAnimSpeed("BlockLoop")`)なので、CSV が1.0なら今まで通り。
    対象: Idle / Patrol / Chase / Caution / Back / HitAir / HitGround / HitDrop / Die / Guard / GuardBreak / Parry、各敵の Init(Idle)。
  - **使っていない所**: EnemyAttack / EnemyAttackPre(攻撃CSVの再生速度を使う)、EnemyAssasined / AirAssasined / PartBrokenKilled(プレイヤーのアニメと速さを合わせている)、BossArm の ImGui の Play。
  - 新しくステートを作ってアニメを流すときも `owner->GetAnimSpeed(key)` を渡すこと。
- MSBuild(Debug x64)でビルドは通った。ゲームでの確認はまだ。
- (追記) **I キーでボスのアニメCSV(`BossEnemyPirateAnim.csv`)を読み直す**。BossEnemyPirate / R0 の Update(Q の読み直しの直後)。
  `DataManager::ReloadBossEnemyPirateAnimData()`(空にしてから読む)→ `m_animNames` と速度の表を入れ直す。今流れているアニメの速度は変わらず、次にアニメが切り替わったときから効く。
  - **I は EnemyManager の「敵をずっと Idle にする」切り替えと同じキー**なので、押すと両方が起きる。背中の腕(BossArmAnim.csv)は読み直さない。

### 2026-10-24 BossPirate.mv1 の更新(アニメ追加)に合わせた作業
- ユーザーが BossPirate.mv1 を新しくした(アニメ 45→60)。フレーム87個の名前・並び・行列、メッシュ、マテリアルは前と同じ(ツールで比較済み)
  → **背中の腕(BossArmL/R)・剣はそのまま使える**(作り直し不要)。
- **テクスチャ**: 新しい mv1 にはテクスチャが無かったので、前の mv1(git の HEAD)から、マテリアルごとにテクスチャ・アルファテスト・色を写して上書き保存した。
  ツールは `tools/BossPirateRetex/retex.cpp`(作業フォルダを `data/Enemy/BossPirate` にして `retex.exe 前のmv1 ログ` で実行)。31個とも前と同じ割り当て(髪/服/体/小物)になったのを確認、画像でも確認。
  - `MV1AddTexture` の戻り値はテクスチャの番号ではない(成功で0)。番号は足した後の `MV1GetTextureNum - 1`。
  - **次に mv1 を更新したときも、マテリアルの並びが同じならこのツールで貼り直せる**。
- **アニメCSV**: 増えた15個を `BossEnemyPirateAnim.csv` と `BossArmAnim.csv` の最後に追加(animSpeed は 1.0)。
  key: `DodgeB/F/L/R`(Dodge_Combat_〜)、`Combo02_01` `Combo02_04` `Combo03_01〜04` `Combo04_02〜04`(Combo_Attack_〜)、`ComboWave05_03`、`AttackUp01`(Attack_Up_01)。
  CSV のアニメ名がすべて mv1 にあること、mv1 のアニメがすべて CSV にあることを確認した。まだどの攻撃CSV・ステートからも使っていない。

### 2026-10-24 敵の攻撃の終わり(attackFinishFrame が空欄のとき)を修正
- `EnemyAttack::Update`: `attackFinishFrame` が負(CSV で空欄 = -1)のときは `m_anim.GetAnimEndFlag()`(animEndFrame を考えたアニメの終わり)で終える。
  前は `今のフレーム >= -1` で比べていたので、空欄の攻撃は始まった瞬間に終わっていた。数字が入っている攻撃は今まで通り。
- MSBuild(Debug x64)でビルドは通った。

### 2026-10-24 敵の連続攻撃(AttackEnd の後に nextAttack でつなぐ)
- 流れ: AttackPre → Attack → AttackEnd →(nextAttack があれば)Attack → AttackEnd → … → Back。攻撃の流れのステートの間なので攻撃権は最後まで持ったまま。
- `EnemyBase::NextAfterAttackEnd`: 今の攻撃の `nextAttack` が0以上なら `m_currentAttackIndex` をそれにして `EnemyAttack(owner, true)`、無ければ今まで通り `EnemyBack`。行数を超える番号は assert。
- `EnemyAttack` のコンストラクタに `isChain`(初期値 false。AttackPre から来る1撃目は false)。`Enter` の最初(アニメ・判定を作る前)で、isChain なら踏み込み先を決め直す:
  - `IsChainAttackLookAtPlayer()` が true: `m_targetPos` = プレイヤーの位置、`ToPlayerLook()`。判定の位置・踏み込みはすぐプレイヤーの方、モデルは数フレームかけて回る。
  - false(普通の敵): 向きはそのまま、`m_targetPos` = 今の位置 + 向き × 1000(`kChainForwardDistance`)。1撃目で通り過ぎた踏み込み先へ戻らないように。
- `EnemyBase::IsChainAttackLookAtPlayer()`(標準 false)。BossEnemyPirate / BossEnemyPirateR0 で true。
- F3 の Attack の情報に `#攻撃の番号` と連撃なら「連」。
- **CSV の書き方**: 1撃目の行の `nextAttack` に2撃目の番号、`attackEndTimeFrame` を短く(5〜15F)、`attackFinishFrame` を振り終わりのフレームに(AttackEnd の間もアニメの残りが流れる)。
  2撃目の行は `attackRange` を0(単体では選ばれない)、`nextAttack` を-1。
- AttackEnd 中は「弱攻撃でもガードしない」ままなので、連撃の間に攻撃を当てられると被弾して連撃が止まる。
- MSBuild(Debug x64)でビルドは通った。**ゲームでの確認はまだ**(CSV にまだ連撃の行が無い)。
- (追記) ボスの攻撃の分岐用に、BossEnemyPirate / BossEnemyPirateR0 に `SelectAttackIndex()` の override(protected)を足した。中身は **ユーザーが実装する**。今は `EnemyBase::SelectAttackIndex()` を呼ぶだけ(TODO コメントあり)。
  - 呼ばれるのは `NextAfterIdle` / `NextOnArrived`(攻撃を選べたら攻撃権を頼んで AttackPre へ)と、Chase の「出せる攻撃があるか」の確認。-1 を返すと攻撃しない。
  - 敵共通の版がしていること: クールタイム中なら-1、`attackRange <= 0`(連撃の2撃目など)は選ばない、プレイヤーとの水平距離が attackRange 以内の攻撃からランダム。

### 2026-10-24 ImGui を docking 版にして、ウィンドウの外に出せるようにした
- `imgui/` を公式の `v1.92.9-docking` に入れ替えた(前の master 版 1.92.9 は公式から手を加えていなかったので、ファイルを上書きしただけ)。
- `imguiApp::Init`: `ImGuiConfigFlags_DockingEnable` / `ViewportsEnable`、角を丸めない・背景を不透明に。
  メイリオ(`C:\Windows\Fonts\meiryo.ttc`、無ければ標準フォント)を読むので日本語も出る。
- `imguiApp::Render`: `UpdatePlatformWindows` / `RenderPlatformWindowsDefault` の前後で DxLib の描画先(RTV/DSV・ビューポート)を覚えて戻す。
- `Application::Init` で `SetAlwaysRunFlag(TRUE)`(外のウィンドウを触るとゲームが非アクティブになって止まるため)。
- **日本語の文字列は `imguiApp::ToUtf8()` を通して出す**(プロジェクトは MultiByte・`/utf-8` なしなので、ソースの日本語も CSV も Shift-JIS)。
- ImGui のウィンドウを外に出すとゲームのウィンドウが非アクティブになるので、その間はキー入力(CheckHitKey)がゲームに入らないかも。

### 2026-10-24 ボスのデバッグウィンドウ(Enemy Debug)
- `Character/Enemy/EnemyBaseDebugWindow.cpp`(EnemyBase のメンバー。EnemyBase.cpp が長いので分けた)。vcxproj/filters に登録。
- `EnemyBase::HasDebugWindow()`(標準 false)。BossEnemyPirate / R0 で true。`EnemyManager::DrawDebugWindows()` を SceneMain の `#ifdef _DEBUG` で、**F2(ImGui 表示)中だけ**呼ぶ(F3 とは関係なし)。
- 中身:
  - Status: ステート名＋情報、HPバー、位置、プレイヤーとの距離(最大の攻撃距離)、攻撃のCT、最後の攻撃、確定ヒット、ガードゲージ、攻撃権・発見・接地・死亡など。
  - Control: **Stop AI**(この敵だけ Idle から動かない。移動系のステートは Idle に戻す。攻撃はウィンドウから出せる)、Lock HP、Reset HP / CT、ステートを直接変える(Idle/Chase/Caution/Back/Guard)。
  - Attack: 攻撃CSVの一覧(クリックで選ぶ・**ダブルクリックか Execute で出す**)。Skip Pre で予備動作を飛ばす。Loop で Idle に戻ってから間隔をあけて同じ攻撃を繰り返す(Stop AI と一緒に使う)。
    出している攻撃は一覧で赤。攻撃権・クールタイムは見ずに出す。連撃(nextAttack)はそのままつながる。
  - 選んだ攻撃の詳細・Status Edit: その場で値を変えられる(**Q で CSV を読み直すと元に戻る**)。
- `SetDebugIdle` を変えた: `m_isDebugIdle` = I キー(全体)|| Stop AI。攻撃中を Idle に戻すのは I キーのときだけ。
- MSBuild(Debug x64)でビルドは通った。**ゲームでの確認はまだ**(外に出したウィンドウの描画・入力、デバッグウィンドウの動き)。

### 2026-10-24 大きくのけぞる被弾ステート(EnemyHitLargeHit)
- `Character/Enemy/State/Hit/EnemyHitLargeHit.h/.cpp`: EnemyHitGround のコピー。違いはアニメ(`HitLargeF` = Hit_Large_Combat_F)と GetName("HitLargeHit")だけ。
  吹き飛ばし・プレイヤーの正面に寄せる処理・終わったら NextAfterRecover(空中なら AirStay)も同じ。コンストラクタは `(owner, HitInfo)`。
  `HitLargeF` は5つの敵のアニメCSV全部にある。向きで B/L/R を使い分けたいなら Enter で選ぶ。
- (追記) `EnemyHitGround` の被弾アニメを `Hit` から **`HitF` / `HitL` / `HitR` のランダム**(`GetRand(2)`)にした。3つとも5つの敵のアニメCSV全部にある。`Hit` の key は EnemyHitAir・確殺(EnemyPartBrokenKilled)でまだ使っている。
- EnemyBase.h に include と friend、vcxproj/filters に登録。**まだどこからも入らない**(OnDamage などで `std::make_shared<EnemyHitLargeHit>(GetWeakPtr(), hitinfo)` に遷移させる)。
- MSBuild(Debug x64)でビルドは通った。

### 2026-10-24 敵の攻撃の踏み込みでガタガタする問題
- 原因(推定): `EnemyAttack::AttackMove` が毎フレーム「`m_targetPos` - 今の位置」で向きを計算し直していたので、速い踏み込み(突進)で目標を通り過ぎると、次のフレームで逆向きになり前後に揺れていた。
  押し戻しの設定(2人で0.5ずつ、1フレーム3回)は変えていない。
- `EnemyAttack::m_moveDir`: 踏み込む向きを `Enter` で1回だけ決めて固定(連撃の向き直しの後)。目標が自分の位置と同じなら今の向き。
- 目標を通り過ぎたら止まる: 1フレームの移動量を「目標までの残りの距離(進む向きの成分)」までに抑える。通り過ぎていたら0。判定のON/OFFはそのまま。
  - 目標はプレイヤーの位置(予備動作の途中まで追う)なので、プレイヤーがそこにいればぶつかって押し戻しで止まる。
- MSBuild(Debug x64)でビルドは通った。ゲームでの確認はまだ。プレイヤーに当たっている間の揺れ(押し合い)が残っていれば、別の対策が要る。

### 2026-10-25 第一ラウンドのボスは攻撃中に怯まない
- `BossEnemyPirateR0::OnDamage`: `isAttacking = IsAttackFlowState(m_currentState)`(AttackPre/Attack/AttackEnd)なら、ダメージ・発見・血しぶきだけ出して return(ガード・ヒットステートに行かない)。HP0ならその場で `EnemyDie`。
  - 確定ヒットの回数・吸い寄せは攻撃中は処理しない。スタンを入れるときは isAttacking の条件に足す。第二ラウンド(BossEnemyPirate)にはまだ入れていない。
- MSBuild(Debug x64)でエラーなし。ゲームでの確認はまだ。

### 2026-10-25 第一ラウンドのボスの技の選び方(状況ルール)
- `BossEnemyPirateR0::SelectAttackIndex`: クールタイム中は-1。その後、上から順に当てはまったらその技(定数は .cpp 先頭)。
  1. 前の全体攻撃から `kLargeAttackInterval`(3)回攻撃した＋全体攻撃(1)の attackRange 以内 → 全体攻撃
  2. 背後(正面との内積 < `kBackDot` -0.5)＋薙ぎ払い(2)の attackRange 以内 → 薙ぎ払い。正面は `m_targetVec`
  3. 距離が `kRushMinDistance`(400)〜`kRushMaxDistance`(1000) → 突進(6)。CSV の attackRange は見ない
  4. どれでもなければ、横斬り(0)かコンボの1撃目(3)を1/2ずつ(attackRange 以内のものだけ)
  - (ユーザーが kLargeAttackInterval を10に変えた)
- 回数は `NextAfterAttackEnd` の override で数える(連撃は最後まで終わって1回)。`m_attackCountSinceLarge`。
- Chase は「SelectAttackIndex が攻撃を返したら攻撃」なので、400〜1000 の距離だと近づかずに突進する。200〜400 は近づく。
- MSBuild(Debug x64)でエラーなし。ゲームでの確認はまだ。第二ラウンドは EnemyBase の選び方のまま。

### 2026-10-26 視野角のオフセット(戻すまでずっと足す)
- `CameraManager::SetFovOffset(angleDeg, blendFrame)` / `ResetFovOffset(blendFrame)` / `FovOffsetUpdate()`。設計は `../進捗/note_カメラの視野角.md` の9章。
  - 今の値から目標へ `blendFrame` かけて EaseOut(2.0)。途中で変えても今の値から続く。**実フレーム**で進む。最後に設定した人が勝ち。
  - `Update`: `m_renderFov = GetFov() + FovOffsetUpdate() + FovPunchUpdate()` を `kFovMin/Max`(10〜120°)で clamp。
  - 演出カメラ中は足さない: `IsFovOffsetCamera()`(PlayerCamera / LockOn / BattleSmooth だけ true)。効き具合 `m_fovOffsetWeight` を `kFovOffsetWeightFrame`(10F)で 0↔1 にするので、出入りで画面が飛ばない。パンチは今まで通りどのカメラでも足す。
    (`IsStageCollisionCamera` は今は全部 true を返すようになっているので、別の関数にした)
- 使っている所: `PhaseManager::ChangePhase` の `BossAppear` イベント(6→7、Area_Boss に入ったとき)で `SetFovOffset(20, 60)`(`kBossFovOffset` / `kBossFovBlendFrame`)。
  戻す処理は無い(リザルトでシーンごと作り直すので)。F4 で飛んでもエリアに入れば広がる。BossAppearCamera 中は効かず、通常のカメラに戻ると10Fで出てくる。
- MSBuild(Debug x64)でエラーなし。ゲームでの確認はまだ。

### 2026-10-26 使っていないカメラステートを削除
- `TitleCameraState` / `ResultCameraState` / `UltStartCamera` / `FinishingFirstCamera` のファイルと、`CameraStateName`・`CameraStateBase::Type`・`ChangeStateFromScene` の case・vcxproj/filters から削除。
- KessatsuUI のラストヒット用の配置(`IsLastHitEvent` / `DrawLastHit`)も削除。いつも必殺技の配置(`DrawUlt`)で出す。CameraManager も受け取らなくなった(`UIManager::InGameInit` の引数は残してある)。
- 他にも使っていない: `FinishingSecondCamera`、`BossAppearCamera` / `Stage1FazeCamera` / `Stage2FazeCamera`(どこからも生成されていない)。
- MSBuild(Debug x64)でビルドは通った。

### 2026-10-26 第二ラウンドのボスに第一ラウンドの中身を移植
- `BossEnemyPirate.h/.cpp` を `BossEnemyPirateR0` の中身で置き換え、背中の腕(BossArm・CreateChildEnemies・Boss Arm Editor の DebugDraw・SetOpacity の腕・メンバー)だけ残した。
  - 入ったもの: 技の選び方(`SelectAttackIndex`・`NextAfterAttackEnd` の回数、定数は .cpp 先頭)、攻撃中は怯まない `OnDamage`、被弾中にクールタイムが明けたら攻撃へ(Update)、被弾は `HitLargeHit` / `HitGround` だけ(空中・叩きつけに行かない)。
  - 定数は R0 と別々に持っている(どちらかを変えてももう片方は変わらない)。
- 移植前のファイルは scratchpad にだけ残してある(git の HEAD にも前の版がある)。
- MSBuild(Debug x64)でビルドは通った。ゲームでの確認はまだ。

### 2026-10-26 第二ラウンドのボスを BossEnemyPirateR1 に改名・CSVを分けた
- `BossEnemyPirate.h/.cpp` → `BossEnemyPirateR1.h/.cpp`(クラス名も)。`EnemyType::BossEnemyPirateR1` / 配置の type `BossEnemyPirateR1`(`Enemies003.csv` のフェーズ8の行も変更)。
  **Unity の EnemySpawnType も `BossEnemyPirate` → `BossEnemyPirateR1` に直すこと**(古い名前のままだと書き出した行が読み込みで飛ばされる)。
- 第二ラウンド用の CSV(最初は第一ラウンドのコピー):
  - `data/Enemy/BossEnemyPirateR1Attack.csv` / `BossEnemyPirateR1Anim.csv`。`DataManager::GetBossEnemyPirateR1AttackRawData / GetBossEnemyPirateR1AnimData`、Q / I の読み直しもこちら。
  - `EnemyStatus.csv` の `BossEnemyPirateR1` 行(R1 の `kStatusType`)。
- 第一ラウンド(R0)は今まで通り `BossEnemyPirateAttack.csv` / `BossEnemyPirateAnim.csv` / ステータスの `BossEnemyPirate` 行を使う。
- MSBuild(Debug x64)でビルドは通った。ゲームでの確認はまだ。
- 注意: Git Bash の `sed -i` は CRLF を LF にしてしまう。ソースを sed で書き換えたら `unix2dos` で戻すこと。

### 2026-10-26 全モデルのマテリアルの色を変更(拡散・反射0.1、環境0.9)
- System.cpp で読んでいる mv1 16個(プレイヤー・刀2本、敵・ガンナー・銃・RPG7・部位、ボス・背中の腕・剣、ステージ2つ)の全マテリアルを
  ディフューズ / スペキュラの RGB = 0.1、アンビエントの RGB = 0.9 にして上書き保存した(アルファはそのまま)。
- ツール: `tools/ModelMaterialColor/`(`matcolor.exe ログ mv1 mv1 ...`、作業フォルダは 2026_winter/2026_winter。値は .cpp 先頭)。保存は圧縮なし(法線・位置・アニメを縮めない)なのでファイルが2〜4割大きくなった。
  マテリアル数・アニメ数・テクスチャ数が保存前と同じことは確認した。
- 元の色はバラバラだった(ボス dif1.0/amb0.2、プレイヤー dif1.0/amb0、Enemy・部位・TestStage は dif0 など)。`red_katana_ult` の赤いマテリアル(dif 0.8,0,0)も灰色になった。元に戻すなら git の HEAD から。
- アンビエントはライトのアンビエントと掛け算になる。ゲームでの明るさの確認はまだ。
- (追記) 武器5つ(katana_blend / red_katana_ult / AK74 / RPG7 / PirateSword)は元の色に戻した(git の HEAD と同じ)。色を変えたのは体・ステージの11個だけ。
- (追記) 一時ライト `TempTopLight` を一度削除したが、やっぱり要るので元に戻した(git の HEAD と同じ)。今も上から照らしている。

### 2026-10-26 ライトの見直し(全体が白っぽいのを直す)
- 原因: DxLibの標準ライト(拡散1.0・反射1.0・環境0.33)が有効のままで、カメラ方向(1.0)・SceneMain(0.4)・TempTopLight(0.6)と重なり、拡散光の合計が約3倍になっていた。
- 変更: `SceneMain::Init` で `SetLightEnable(FALSE)`(標準ライトを切る。デストラクタで TRUE に戻すのは前から)。
  カメラのライト 拡散1.0→0.6・反射0.5→0.3(`Camera.cpp`)。TempTopLight 拡散0.6→0.5、環境0.25→0.58(切った標準ライトの環境光0.33の分を足した)。
- キャラ・ステージのモデルはマテリアルが「拡散0.1・環境0.9」なので、環境光の合計を保てば明るさはほぼ変わらない(プレビューで確認)。拡散光が効く武器や列車ステージは暗め・くっきりになる。
- **TempTopLight を消すときは環境光(0.58)の分をどこかに移すこと**(消すとキャラが暗くなる)。ゲームでの確認はまだ。

### 2026-10-26 第二ラウンドのボスがガードしたら背中の腕もガードする
- 方針(会話で決めた): キャラは `EnemyBase → BossBase(予定、R0/R1 の共通部分) → R0 / R1`、腕は EnemyBase のまま。
  ステートは `EnemyStateBase` をそのまま使い、ボス専用の動きは**共通のステートを継承したボス用のステート**で書く(EnemyBase に OnStateChanged のような通知は足さない)。腕は言われたアニメを流すだけ。
- `Character/Enemy/BossPirate/State/BossGuard.h/.cpp`(`EnemyGuard` 継承)。vcxproj/filters に登録。
  Enter で親の Enter の後に腕へ `BlockLoop`(0.5倍、ボスと同じ)、Exit で親の Exit の後に腕を Idle に戻す。
- `BossArm::PlayAnim(key, isLoop, timeScale)`(BossArmAnim.csv の key、速度は CSV の animSpeed を掛ける) / `ReturnToIdle()`(EnemyIdle へ)。
- `BossEnemyPirateR1::GetLeftBackArm / GetRightBackArm`(lock して返す)。`OnDamage` のガードへの移行を `BossGuard` にした。
- ガードブレイク・弾きは EnemyGuard の中で `EnemyGuardBreak` / `EnemyParry` を直接作るので、今は Exit で腕が Idle に戻るだけ。
  ブレイクで腕を切り離して打ち上げるときは、EnemyGuard に次のステートを作る virtual を足して BossGuard で上書きする予定。
- デバッグウィンドウの Guard ボタンは普通の `EnemyGuard` を作るので腕は動かない。確認は実際に攻撃してガードさせる。
- MSBuild(Debug x64)でビルドは通った。**ゲームでの確認はまだ**(背中の腕の Block_Loop が「前に出す」形に見えるか)。

### 2026-10-26 背中の腕の切り離し Step1(ガードブレイクをボス用に差し替える入口)
- 方針(会話で決めた): 見た目は背骨の上書きを続けて、切り離した瞬間の背骨の行列＋移動・回転で描く(案1a)。動きは最初は決めた軌道だけ、あとで当たり判定・空中ステート(案2b)。
  手順: Step1 ガードブレイクで腕に知らせる → Step2 `BossArmDetached` / `BossArmReturn` で上げて戻す(見た目だけ) → Step3 当たり判定・Yの打ち上げの対象・吸い寄せ。
- `EnemyGuard::CreateGuardBreakState()`(protected virtual、標準は EnemyGuardBreak)。`OnGuardHit` のガードブレイクはこれで作る(ここまではユーザー)。
- `BossGuard::CreateGuardBreakState` で `BossGuardBreak` を返す。`Character/Enemy/BossPirate/State/BossGuardBreak.h/.cpp`(`EnemyGuardBreak` 継承、vcxproj/filters に登録)。
  Enter / Exit は親を呼ぶだけ。腕の `Detach()` / `RequestReturn()` の呼び出しは **TODO のコメント**(Step2 で BossArm に作ったら外す)。
- MSBuild(Debug x64)でビルドは通った。ゲームでの確認はまだ(F3 でボスのステート名が BossGuardBreak になるか)。

### 2026-10-26 F4 で第一ラウンドから第二ラウンドへ飛ぶ
- `PhaseManager::DebugSkipToBossPrevPhase`: 今のフェーズが R0 のいるフェーズなら、敵を消して R1 のフェーズへ `ChangePhase`(event は None、プレイヤーはそのまま)。それ以外は今まで通りボスの手前へ。
- `PhaseManager::FindEnemyPhase(type)`(その種類の敵がいる一番早いフェーズ、いなければ-1)を追加。
- MSBuild(Debug x64)でビルドは通った。ゲームでの確認はまだ。

### 2026-10-26 ボスのやられ判定をカプセルに
- R0 / R1 の `m_hitCol` を球からカプセルにした。値は押し戻しの判定と同じ(`bodyColOffsetY` / `bodyColHeight` / `bodyColRadius`)。
  ステータスの `hitColRadius` / `hitColOffsetY` はボスでは使っていない(普通の敵は今まで通り球)。
- MSBuild(Debug x64)でビルドは通った。ゲームでの確認はまだ。

### 2026-10-27 ToiletMech(新しいボス候補)の mv1
- 方針(会話で決めた): Sci-Fi ToiletMech を新しいボスにし、今の海賊ボスは中ボスに回す予定。腕が取れる部位破壊は見た目が変なのでやめる。
  案: ガードブレイクで膝をつかせ、プレイヤーが頭(便器)の高さまで上昇して追撃(頭は被ダメ増)。部位破壊は機械の部品を消す・機能を止める形(ジェットパック・配線など)。
- `data/Enemy/ToiletMech/ToiletMech.mv1`(Skin 3、アニメ40個)、テクスチャは `Texture/`(BaseColor の 4096 TGA を 2048 PNG に。体と便器の2枚)。まだゲームのコードからは使っていない。
  - 骨格は UE 形式(`pelvis` / `head` / `toilet_joint` など、フレーム281)。メッシュはフレームごとに分かれている(`JetpackSpine1` など。部位を `MV1SetFrameVisible` で消せる)。
  - 大きさは Tポーズで高さ約230(cm)。マテリアルは他の体のモデルと同じ 拡散・反射0.1 / 環境0.9。MetallGloss は使っていない。
  - **顔のパネル(便器の正面の黄色い顔)と体の赤・黄のライトは Emissive テクスチャ**にある。DxLib の mv1 には自発光のテクスチャが無いので、
    build_mv1 で BaseColor に Emissive を加算して焼き込んでいる。光っては見えない(ライトで暗くなる)。光らせたいなら顔の部分だけ別マテリアルにして MV1SetMaterialEmiColor か、シェーダーで。
- 作り方: Unity(`ninja_motion`)の `Assets/Editor/ToiletMechExport.cs` → `Assets/Exported/ToiletMech.fbx`(`SkinnedAnimFbxExporter` を使う。プレハブ Skin 3 の Animator Controller の全クリップ。
  バッチモードなら `Unity.exe -batchmode -projectPath ... -executeMethod ToiletMechExport.Run -quit`、エディタなら `Tools > ToiletMech > Export Skin3 FBX`)
  → DxLibModelViewer(Setting.ini の `LoadAndSave=1` にしたコピーに FBX を渡す)で `ToiletMech.mv1`
  → `tools/ToiletMech/build_mv1.exe 元のmv1 "Unityの Textures/Skin 3" 出力フォルダ` でテクスチャ・色を貼って保存(preview.png も出る)。
  - `SkinnedAnimFbxExporter` は止まったポーズだけのクリップ(Idle1_Toilet)も書き出すようにした(前は「骨が動かない」で空になっていた)。
  - エディタを開いたまま2回続けて書き出したら Unity が落ちた。続けて書き出すならバッチモードで。
- (更新)**Humanoid で書き出し直した**。4スキンのモデルと40アニメを全部 Humanoid に(ToiletMechExport の `SetupHumanoid`)。
  - ボーンの割り当てが入っていたのは Skin1 だけ(自動だと右手が見つからない)。Skin2〜4・アニメは Skin1 のアバターをコピー。アニメの移動・回転は全部ポーズに焼き込み。
  - 書き出しは **XZ だけ消す**(root・pelvis の XZ を1フレーム目に固定)。**Y は残す**(KnockStart で膝をつく、Death で倒れるなど、腰の高さが動く)。全アニメで腰の XZ の動きが0なのを確認した。
  - Humanoid にしたので動かなくなった骨: `spine_03` / `spine_05`(背骨の途中。割り当ては spine_01=Spine、spine_02=Chest)、左手の指先、`ball_l/r`、Turn系の `root`、
    TransitionIdle1ToIdle3 の `toilet_joint` と配線(便器が動くのはこのアニメだけ)。気になったら Skin1 の割り当てを Chest=spine_03 / UpperChest=spine_05 にする。
  - 前の Generic 版の mv1 は残していない(作り直すなら ToiletMechExport を Generic に戻す)。
- (更新)**頭を便器からゴーレムの兜(メカ風に塗り直し)に替えた**。`ToiletMechExport.BuildMechWithHelmet`:
  - 便器のメッシュ(マテリアルが `_Toilet_`)と、便器につながるケーブル(頂点の半分以上が `wiresToilet` の骨で動くメッシュ6個)を消す。顔のパネルも便器と一緒に無くなった。
  - `Assets/StoneGolem/Prefab/StoneGolem_Armor_Helmet` を今の形で焼いて、便器の幅×0.7(`HelmetWidthRate`)に縮め、底を便器の底に合わせて `toilet_joint` の子にする(骨で動かない固い部品。mv1 ではフレーム `Helmet`)。
    位置・回転を直すなら `HelmetOffset` / `HelmetEuler`。
  - テクスチャ `ToiletMechHelmet_Albedo.png`(`MakeHelmetTexture`): ゴーレムの兜の Albedo の明るさを暗い金属〜明るい金属に、金色の縁をメカの黄色に、Emission を黄色の線(強さ `HelmetGlowRate` 0.35)に。マテリアル名は `M_ToiletMech_Helmet`。
  - build_mv1 の4つ目の引数に兜の PNG を渡す(`Assets/Exported/ToiletMechHelmet_Albedo.png`)。便器のマテリアルが無いので便器のテクスチャは消える。
  - 高さは Tポーズで約200 になった(兜は便器より低い)。
- Unity エディタを開いたまま動かすとき: `Library/ToiletMechRun.txt` に関数名(`RunExportOnly` / `ShotAll` など)を書いてエディタを前に出すと、スクリプトの読み込み後に1回実行する。
  `ShotAll` は兜付きのメカを撮って `Library/ToiletMechShot_*.png` に出す(プレビューシーンなので開いているシーンは写らない)。

### 2026-10-27 新しいボス BossEnemyKingmech
- `Character/Enemy/Kingmech/BossEnemyKingmech.h/.cpp`: **BossEnemyPirateR0 と同じ中身**(技の選び方・攻撃中は怯まない OnDamage・被弾中にCTが明けたら攻撃・Q/I の読み直し)。vcxproj/filters に登録。
  - 違い: モデルは `AsyncData::KingmechModel`(`data/Enemy/ToiletMech/ToiletMech.mv1`)、`kModelScale` = 2.3(高さ約460)。剣(BossPirateWeapon)・部位破壊で落ちるパーツ・Z/X のデバッグ部位破壊は無し(`OnHeadBreak` / `OnPartBreak` はフラグだけ)。
- CSV:
  - `data/Enemy/BossEnemyKingmechAnim.csv`: 海賊ボスのアニメCSVと**同じ key** を全部持ち、中身を ToiletMech のアニメに割り当てた(Idle=Idle2、攻撃は Attack1〜5・Attack6_Shoot・Roar など)。
    ガード(Block系)・処刑される側(〜Victim)・回避のアニメは ToiletMech に無いので、Idle3・GetHit・KnockDeath・Walk で代用。`Roar` / `Shoot` / `Turn90L/R` / `Turn180` の key も足した(まだ使っていない)。
  - `data/Enemy/BossEnemyKingmechAttack.csv`: `BossEnemyPirateAttack.csv` のコピー(説明の文だけ変更)。**フレームの数字は海賊のアニメ用のまま**なので、判定の出るタイミング・止めるフレームは合っていない。ゲームで見て直す。
  - `EnemyStatus.csv` の `BossEnemyKingmech` 行: `BossEnemyPirate` 行のコピー。体・やられ判定の半径を 75→100、leftArmFrame=20(upperarm_l)、headFrame=123(head)。ガード率は0のまま(ガードのアニメが無い)。
- `EnemyType::BossEnemyKingmech` / 配置の type `BossEnemyKingmech`(StringToEnemyType・EnemyManager::CreateEnemy)。Unity の `EnemySpawnType` にも追加した。
- 配置: `Enemies003.csv` のフェーズ8(海賊と同じ 0,-1170,31500・180度・Idle・group Boss)。**R1(第二ラウンド)の行は消した**。
  遷移 `7 AllDead→8 / None`(R0 → Kingmech)、`8 AllDead→-1 / GameClear`。海賊(R0)は Kingmech の前の中ボス扱い。R1 のクラス・CSV はコードに残っている。
- F4: ボスのフェーズ中に押すと次のボスへ(R0 → R1 → Kingmech の順で、配置に無いものは飛ばす。今は R0 → Kingmech)。
- (追記)**海賊のボスのアニメ60個を Kingmech に足した**(Humanoid なので流せる)。mv1 のアニメは 40+60=100 個。フレームの番号は変わっていない。
  - `ToiletMechExport.Export` で `Assets/BossAnim.controller`(BossPirate.mv1 を作ったときのコントローラー)のクリップを足す。名前がかぶるもの・Humanoid でないものは飛ばす(今回は0個)。
  - FBX が約320MB になり、ビューアーの変換に数分かかる(待つ時間を長くすること)。
  - アニメCSV: **最初の版(メカのアニメ)のまま、ガード(Block系の5つ)だけ海賊のアニメ**(Block_Start / Loop / Hit / Hit_Break / End)。
    ほかの海賊のアニメは mv1 に入っているだけで、CSV からは使っていない(使うときは animName に海賊のアニメ名を書く)。攻撃CSVのフレームは海賊用のままなので、メカの攻撃アニメとは合っていない。
  - ガードのアニメができたので、ガードさせたいならステータスの guardRate を上げればよい(今は0)。
- MSBuild(Debug x64)でビルド・リンクは通った。アニメCSVのアニメ名が全部 mv1 にあることは確認。**ゲームでの確認はまだ**(向き・大きさ・当たり判定・攻撃のタイミング・首の向き)。

### 2026-10-28 F4 のボス探しを遷移表(フェーズ)で行う
- `DebugSkipToBossPrevPhase`: 敵の種類で探すのをやめ、遷移表の `BossAppear` の行をボスへ進む行とする(`FindEnemyPhase` は削除)。
  - 今のフェーズがその行の to 以上(ボス戦中)なら、今のフェーズから出る行の to(>0)へ飛ぶ(敵を消す、プレイヤーはそのまま)。それ以外は今まで通り from へ飛んでエリアの手前に移す。
  - ボスの種類を変えても F4 が効く。遷移表に BossAppear が無いステージ(PhaseStage004 など)では何もしない。フェーズ番号はボス戦以降が小さくならない前提。
- MSBuild(Debug x64)でビルドは通った。ゲームでの確認はまだ。

### 2026-10-28 敵の攻撃CSVで予備動作をなくせるようにした
- `preAnimName` が空欄なら、EnemyAttackPre の Enter で予備動作のアニメに切り替えない(前は GetAnimName の assert で止まった)。
- `preTime` / `preLookTime` は空欄なら0(前は数字が必須)。
- **予備動作なしの書き方**: preAnimName〜preLookTime を全部空欄。AttackPre を1フレームだけ通り、プレイヤーの方を向いてから攻撃する(攻撃権もそのまま)。
- CSV の2行目(説明)はまだ書き換えていない。MSBuild(Debug x64)でビルドは通った。ゲームでの確認はまだ。

### 2026-10-28 Kingmech のアニメCSVを作り直した
- `BossEnemyKingmechAnim.csv` = **海賊の `BossEnemyPirateAnim.csv` の60行そのまま**(key・アニメ・速度とも同じ) ＋ **メカのアニメ40行(key = mv1 のアニメ名)**。
  - コードが使う key(Idle / Walk / Hit / Block〜 / KnockDown〜 / 〜Victim など)は**海賊のアニメが流れる**(ユーザーが選んだ)。メカの動きにしたい key は animName をメカのアニメに書き換える。
  - メカの `Run` は海賊の key `Run` と重なるので key を `Run_Mech` にした。
  - アニメ名が全部 mv1 にあること、攻撃CSVの key が全部アニメCSVにあることは確認した。
- 攻撃CSV `BossEnemyKingmechAttack.csv` はユーザーがメカの key に書き換えた(下の表)。予備動作はダッシュアタック以外は空欄(予備動作なし)。
  **フレームの数字は海賊の攻撃のまま**なので、判定・止めるフレームはゲームで見て直す。

### Kingmech の攻撃(10/28 決定)
| index | 名前 | アニメ | 中身 |
|---|---|---|---|
| 0 | 横なぎ | Attack1 | |
| 1 | 範囲攻撃 | Attack2 | (決定のリストには無い。残すか決める) |
| 2 | 踏みつけ | Attack3 | |
| 3 | 地面パンチ | Attack4 | 前方へ一直線に地面からとげ・炎が順に噴き出す(Wave)。中距離用。nextAttack=4 のまま |
| 4 | ダッシュアタック | Attack5 | 突進。予備動作 AttackPre1(海賊のアニメ)。nextAttack=5 のまま |
| 5 | 火炎放射 | Attack6_Shoot | **特殊**。モデルを回転させて全体攻撃 |
| 6 | ミサイルの雨 | Roar | **特殊**。背中のパックからミサイルを撃ち、プレイヤーの周りに降らせる |
- nextAttack(3→4→5)は海賊のコンボのコピーのまま。連撃にしないなら -1 にする。
- **特殊攻撃の作り方(案、まだ作っていない)**: 攻撃CSVの最後に `special` 列(空欄=普通、`FlameSpin` / `MissileRain`)。
  `EnemyAttackPre.cpp` で `EnemyAttack` を直接作っている所を `owner->CreateAttackState()`(仮想関数、標準は EnemyAttack)にし、
  Kingmech で special を見て専用のステート(`EnemyAttack` を継承 → 攻撃の流れ・攻撃権・怯まない処理がそのまま使える)を返す。
  予備動作・攻撃力・吹き飛ばし・後隙・CT・attackRange は今の列を使い、専用の値(回る速さ・ミサイルの数など)は最初はステートの .cpp の定数。
- エフェクトの案(会話で出したもの): 地面パンチのとげ・炎の Wave、火炎放射、ミサイルと予告の円。Effekseer MCP で作る。
- (10/28) Kingmech は基本追いかけない・攻撃のサイクルが速い・技の選び方も変える予定。
  `BossEnemyKingmech.h/.cpp` に Next〜 の override を全部足した(NextAfterIdle / NextOnArrived / NextAfterCaution / NextAfterAttack / NextAfterParry / NextOnPlayerFound / NextAfterRecover。NextAfterAttackEnd は前から)。
  **中身はまだ EnemyBase を呼ぶだけ**(動きは変わらない)。ビルドは通った。
  - 気をつけること: 攻撃権の全体の間隔 30F(`AttackTokenManager` の kGlobalAttackInterval)・Idle の長さ(ステータスの idleTime)・CT もサイクルの速さに効く。
    EnemyIdle はプレイヤーの方を向かない(ToPlayerLook がコメントアウト)。Update の「被弾中に CT が明けたら攻撃」は Next〜 を通らず EnemyAttackPre を直接作っている。

### 2026-10-29 Kingmech のガトリング(部位破壊で落とす)のモデル
- 方針(会話で決めた): ガードブレイクで**右腕のガトリングを切り落とし、回して投げ返して爆発**(相手の弾薬で爆発する、という納得感)。腕まるごとはやめた。
- **モデル**: `data/Enemy/ToiletMech/KingmechGatling.mv1`(骨・アニメ無し、テクスチャは同じフォルダの `Texture/` の体のもの)。まだコードからは使っていない。
  - 元は ToiletMech.mv1 のフレーム `polySurface789`(メッシュ1個、ガトリングだけ。腕は別のメッシュ)。骨は `lowerarm_r` にほぼ100%。肩へのケーブルは外した。
  - 頂点は **lowerarm_r の空間(回転だけ)**、**原点はガトリングの真ん中**(回すときの中心)。大きさ 約114×35×24(倍率1のとき)。
- **ゲームでの使い方**:
  - ボスのガトリングを消す: `MV1SetMeshVisible(ボス, MV1GetFrameMesh(ボス, MV1SearchFrame(ボス, "polySurface789"), 0), FALSE)`(前腕は残る)。
  - 切った瞬間の置き場所: `MV1SetMatrix(ガトリング, MMult(MGetTranslate(VGet(-52.542f, -5.352f, 3.009f)), MV1GetFrameLocalWorldMatrix(ボス, lowerarm_r)))`。
    ボスの kModelScale(2.3)もこの行列に入っているので、そのあとも同じ倍率を掛けて描く。Idle2・Attack1・Attack6_Shoot でボスのガトリングにぴったり重なることを画像で確認した。
- 作り方: `tools/KingmechGatling/`(build.bat で `build.bat extract` など)。`extract.exe ToiletMech.mv1 出力フォルダ` → KingmechGatling.mv1(.x は消した)。
  オフセットは extract_log.txt の center。`verify.exe ボス.mv1 ガトリング.mv1 出力フォルダ` で重ねた画像(切り出した方を赤く)。probe / weights / shot は調べる用。

### 2026-10-29 ガトリングを切り落として投げ返す(BossPartThrow)
- 流れ(**切り上げが出てからは全部自動**): ガードブレイク → チャンス中に Y → 打ち上げ(GuardBreakAttack0) → 切り上げ(GuardBreakAttack1)が Kingmech に当たる
  → ガトリングが切れて跳ね上がり、プレイヤーの左手へ寄って回る → 切り上げのアニメが終わったら `PlayerStateBossPartThrow`(空中で止まって空中弱5のモーション)
  → 弱5の攻撃判定の開始フレーム(ComboChain の attackColStart の1つ目)で投げる → ボスの spine_03 へ飛んで爆発 → プレイヤーはモーションが終わったら Fall。
- `Character/Enemy/Kingmech/Part/KingmechGatling.h/.cpp`: ボスが Init で作って持つ(shared_ptr)。ガンナーの銃と同じく持ち主のボスを weak_ptr で持ち、ボスのモデル・プレイヤーはボスから取る。爆発したらボスの `OnGatlingExploded()` を直接呼ぶ(friend)。Phase = Attached / Cut / Hold / Thrown / Gone。当たり判定なし(爆発はボスとの距離)。
  - Cut でボスのガトリングのメッシュを消し、同じ位置・向き・大きさから始める。定数(跳ね上がり・手へ寄せる長さ・回る軸と速さ・投げる速さ・爆発の距離)は .cpp の先頭。
  - 持たせる手は `hand_l`(右手は刀)。回す軸 `kSpinAxis` はモデルの空間の Y(見て直す)。
  - 爆発のエフェクトは**仮でスキル3の着地(GhostSkill3ImpactEffect)**。専用の爆発を Effekseer で作る。
- `Character/Enemy/Kingmech/State/BossPartThrow.h/.cpp`(敵): 膝をついて待つ(KnockStart → KnockLoop)。爆発したら KnockEnd で立ち上がり NextAfterRecover。
  600F 待っても投げられなければボスが自分で投げさせる。この間の被弾はダメージだけ(HPは1残す)。
- `BossEnemyKingmech::OnDamage`: `data.comboIndex == GuardBreakAttack1` かつガトリングが付いていたら `CutGatling`(ダメージ・部位破壊フラグ・BossPartThrow・`player->RequestBossPartThrow`)。
  爆発で `kGatlingExplodeDamage`(300)。HP が0なら EnemyDie。
- `EnemyBase::ThrowPart()`(仮想、標準は何もしない)。プレイヤーは `m_bossPartThrowTarget` を見て、切り上げの入力・空中コンボへの派生をせずに投げに行く。
  `PlayerStateBossPartThrow` は無敵。途中で抜けても Exit で投げる。
- `AsyncData::KingmechGatlingModel` を追加。MSBuild(Debug x64)でビルドは通った。**ゲームでの確認はまだ**
  (切れる位置・手に寄る速さ・回り方・投げのタイミング・爆発の位置。ボスのガード率が0なのでブレイクさせるにはステータスの guardRate を上げる)。
- (11/05)**投げのカメラ** `Camera/CameraState/BossPartThrowCamera.h/.cpp`(`CameraStateName` / `Type` 23、vcxproj/filters に登録)。`PlayerStateBossPartThrow` の Enter で切り替え、Exit で PlayerCamera に戻す(今のカメラがこれのときだけ)。ロックオン中は `SyncLockOnState` で LockOnCamera へ。
  - 水平角度: Enter で1回だけ決める。`atan2(プレイヤー→敵)` ± 60度(今のカメラに近いほう。判定は `BattleSmoothCamera::DecideRotateSide` と同じものを `DecideAngleH` に持っている。`BattleSmoothCamera` の `kRotateAngle` を変えたらこちらの定数も変えること)。敵が取れなければ今の角度。
  - 垂直角度: `kAngleV` = π/10 + 5度。位置は PlayerFollowCamera と同じ(`GetCameraFocusPos` + 高さ150、距離350)。スティック・引きずり・Lerp は無し。ブレンドはプレイヤー中心の Slerp 30F(EaseOut 2.0)。
  - ボス戦の視野角 +20° が消えないように `IsFovOffsetCamera` の対象に入れた。
  - 投げは約57F、ステート全体は約73Fで、爆発の前に戻り始めることがある。MSBuild(Debug x64)でビルドは通った。**ゲームでの確認はまだ**。
- (11/05)**ガトリングの補給**: 爆発で失ったあと、攻撃4回(`kGatlingSupplyInterval`)で `Kingmech/State/KingmechGatlingSupply`(vcxproj/filters に登録)へ。ミサイルのターンより優先。
  Phase = Call(Roar 30F)/ Drop / Recover(Idle 60F)。`IsAttackFlowState` に入れたので補給中は怯まない(ダメージは通る)。切り落としと同じくガトリングは `Attached` に戻るので、また切れる。
  - `KingmechGatling` に Phase `Supply`。腕に重なる行列に高さ(`kSupplyHeight` 1500)だけ足して上から落とす(`kSupplyFrame` 30F)。着いたらミサイルの爆発(`kSupplyEffectScale` 8)を出してボスのメッシュを表示。
  - キャンセルは作っていない。補給中に死ぬと、倒れていくボスにガトリングが付く(残り最大30F)。気になったら `UpdateSupply` で死亡を見て止める。
  - ガトリングが `Attached` でない間は全体攻撃(5番 Attack6_Shoot)を選ばない。攻撃CSVの nextAttack は全部 -1 なので連撃からも入らない。
  - F2 の Enemy Debug の「Gatling Supply」ボタンで試せる(付いていたら外してから補給)。MSBuild(Debug x64)でビルドは通った。**ゲームでの確認はまだ**(落ちる高さが画面に入るか・付く瞬間のずれ・爆発の大きさ・Roar の揺れ)。
- (11/05)**Kingmech を1.5倍に**: `kModelScale` 2.3→3.45(高さ約690)。`EnemyStatus.csv` の体 60/360/100→110/520/150(足元の高さは前と同じ)。`kEnemyDistance` 75、突進 600〜1500、ガトリング `kExplodeDistance` 225・爆発45、補給 2250・12。
  プレイヤーの `ComboChain01.csv` は変えない。切り上げが低く見えるので、`BossAppear` で `Player::SetAttackRiseScale(kBossAttackRiseScale)`(1.22、PhaseManager)。`InitVerticalMove` で上昇の攻撃だけ moveSpeedY に掛ける(高さは約1.5倍)。戻す処理は無い(リザルトで作り直す)。ボス戦中の雑魚敵にも効く。**ゲームでの確認はまだ**。手で回すガトリングも1.5倍で見える(m_baseRot にボスの倍率が入るため)。
  `BossEnemyKingmechAttack.csv` の attackRange(300)・colRadius・colForwardOffset・colOffsetY も1.5倍にした。0〜2番の colRadius は元から0(ほぼ当たらないはず。値を決める)。

### 2026-10-29 列車ステージの明るさに差をつけた(コントラストが薄い・地味と言われた対策)
- 戦う場所を明るく、トンネルと遠くを暗くした。値は `Stage.cpp` 先頭(`kTunnelColorScale` 0.45 / `kTrainColorScale` 1.15 / フォグ 2000〜5000、色 8,8,10)。
  - `Stage::GameInit`(トンネルがあるとき): トンネルの環境光・拡散を×0.45、列車の環境光だけ×1.15(拡散は血殺のフォグが MV1SetDifColorScale で使うので触らない)。
  - `Stage::Draw`: 列車とトンネルを描く間だけ暗いフォグ。血殺のフォグがかかっているとき(`GetFogEnable()`)はそちらを優先。キャラ・エフェクトにはかけない。
  - mv1 は変えていないので、Unity から書き出し直しても効く。マテリアル名が M0〜 で床だけを選べないので、列車は全体を明るくしている。
- 見た目の確認は preview.exe の改造版(scratchpad)で、ゲームと同じライトで比べた。MSBuild(Debug x64)でビルドは通った。**ゲームでの確認はまだ**。

### 2026-10-29 ミサイルの雨のエフェクト(Effekseer MCPで制作)
- 場所: `data/Effect/Kingmech/`(`Texture/`・`Model/`)。血しぶきと同じ **1/20 スケールで作成、ゲームでは20倍で再生**。設計は `../進捗/note_ミサイルの雨の設計.md` の段階に合わせて3つ。まだコードからは使っていない(System の AsyncData にも未登録)。
  - `MissileWarning.efk`(Warning 45F): 着弾位置の地面に赤い予告の円。外周の輪＋目盛り、外側で回る破線、中の塗り(だんだん濃く)、**中心から広がる橙の円が45Fで外周に届く**(=着弾までの残り時間)、30F〜で3回点滅。20倍で半径約190。
  - `MissileFall.efk`(Falling 15F): 高さ60(=1200)から速度4/Fで真下に落ち、**15Fでちょうど y=0**。自作のミサイルのモデル(先端が赤・黄の帯・灰色の胴・尾翼4枚)＋噴射の光と炎＋光の尾＋煙の柱(着弾後30Fほど残って消える)。再生位置は着弾点(地面)。
  - `MissileExplode.efk`(Explode): 閃光(5F) → 火球(〜28F) → 黒っぽい重い煙が上がって約1秒で消える。地面に衝撃波の輪・橙の光・外へ広がる砂ぼこり・火の粉、焦げ跡(150Fで消える)。20倍で火球の半径約180。
  - 爆発の半径(kExplodeRadius)を変えたら、3つとも同じ倍率で拡大すれば予告の円と合う(20倍で半径約200 → 例: 半径150なら15倍)。
- 素材: テクスチャ `WarnRing / WarnFill / WarnDash / ShockRing / Scorch / SparkStreak` とモデル `Missile.efkmodel` は `tools/KingmechMissileFx/`(gen_fx_textures.ps1 / gen_missile_model.ps1、PowerShell。**BOM付きUTF-8で保存すること**)で作った。
  `MissileSmoke / MissileFire / MissileGlow` は Effekseer 付属サンプル(01_Pierre01 の Smoke / Fire / Particle_Soft)のコピー(煙と火は2×2のシート)。
- 編集用の `.efkefc` も同じフォルダにある。**ゲームでの確認はまだ**(大きさ・暗さ・煙が多すぎて避けにくくないか・ミサイルのモデルがDxLibで出るか)。
- 組み込み(10/29、ビルドは通った・ゲームでは未確認):
  - AsyncData に `KingmechMissileWarningEffect / FallEffect / ExplodeEffect` を追加して System で読み込み。
  - `Kingmech/Part/KingmechMissile`(新規): Warning 45F → Falling 15F → Explode 4F → Finished。段階が変わるときにエフェクトを20倍で再生、着弾で予告の円を止める。タイマーはタイムスケールで進める。**攻撃判定はまだ無い**(FixedAttackCol が未作成)。
  - ボスが `m_missiles` を持ち `FireMissile(landPos)` で追加。Update で回して終わったものを消す。ボスが消えたら残りも消す。
  - **デバッグ: M キーでプレイヤーの足元に1発**(F は敵を出すのに使用中)。
  - 次: ゲームで見る → FixedAttackCol で判定 → 攻撃ステート(KingmechMissileRain)で複数発。

### 2026-11-03 Kingmech のミサイルのターン(KingmechMissileTurn)
- 方針(会話で決めた): ミサイルは攻撃CSVの1行ではなく、**中央へ移動 → 撃ちまくる → 後隙** の専用ステート。`EnemyAttack` は継承しない(アニメ1本で終わる作りに合わないため)。`BossPartThrow` と同じ作り。
- `Kingmech/State/KingmechMissileTurn.h/.cpp`(vcxproj/filters に登録)。Phase = Move / Fire / Wait / Recover。定数は .cpp 先頭。
  - Move: `ChaseTarget(m_arenaCenter, 50, 8)`、アニメ `Run_Mech`。着くか300Fで Fire。落下禁止オン。
  - Fire: `Roar` のループ、プレイヤーの方を向いて撃つ(撃ち方は下の追記)。着弾の高さは中央の y。
  - Wait: `HasMissile()` が false(全部落ちた)まで。Recover: `Idle` で90F → `NextAfterRecover`。
- ボス: `m_arenaCenter` = 出てくる位置(startPos)。`m_attackCountSinceMissile` を `NextAfterAttackEnd` で数え(連撃は最後まで終わって1回)、`kMissileTurnInterval`(6)以上なら `NextAfterIdle` の最初でこのステートへ(0に戻す)。攻撃権は取らない。
- (11/05)`EnemyBase::IsAttackFlowState` を virtual にし、Kingmech で `KingmechMissileTurn` も攻撃中に含めた。ターン中の被弾はダメージだけ(怯まない・HP0 で死ぬ)。デバッグの敵Idleでもターンが止まる。ビルドは通った。ゲームでの確認はまだ。
- **まだ**: ガードブレイクの切り上げでガトリングが切れて中断する。
  攻撃CSVの6番(表ではミサイルの雨)は、コードでは突進(`kRushAttackIndex`)。
- MSBuild(Debug x64)でビルドは通った。**ゲームでの確認はまだ**(移動の速さ・Roar のループ・撃つ数と間隔)。
- (追記)デバッグ: F2 の Enemy Debug に「Kingmech」の欄。**Missile Turn ボタンですぐこのステートへ**(数も0に戻す)。横に今の数 / 間隔。
  `EnemyBase::DrawDebugWindowExtra()`(仮想、標準は空。Control と Attack の間で呼ぶ)を Kingmech が上書き。
- (追記)撃ち方を変えた: **プレイヤーの足元に1発を30Fおきに5回 × 3セット、セットの間は90F休憩**(`kShotNum` / `kSetNum` / `kFireInterval` / `kSetRestTime`)。輪・ランダムの撃ち方は消した。
  3セット目の後は今まで通り Wait(全部落ちるまで、最後の1発から約64F)→ Recover(90F)。撃ち始めは Fire に入って30F後。
- (追記)**ミサイルの当たり判定**: プレイヤーの着地の衝撃(`m_burstAttackCol`)と同じ作り。
  - `Collision/FixedAttackCol.h/.cpp`(vcxproj/filters に登録): `AttackCol` を継承して `ApplyPos` だけ「決めた位置に置く」に変えたもの(AttackCol は毎フレーム持ち主の位置へ動くため)。
  - `KingmechMissile`: コンストラクタで撃ったボス(weak_ptr)を受け取る。Explode に入ったとき `CreateExplodeCol` で着弾位置に球(半径 `kExplodeRadius` 190、中心は地面)、`{Enemy, Attack}`、`lifeTime` = `kExplodeTime`(4F)。攻撃力 `kExplodePower`(150、仮)。
  - CollisionManager は判定を weak_ptr で持つので、ミサイルが `m_explodeCol`(shared_ptr)で持つ。寿命かミサイルが消えたときに一覧から外れる。
  - 何もしていないのでジャスト回避もできる。プレイヤーは被弾でノックバックの値を使わないので、吹き飛ばしは無い(ダメージ＋被弾のモーション)。
  - MSBuild(Debug x64)でビルドは通った。**ゲームでの確認はまだ**(F3 で赤い球が4F出るか、当たる範囲が予告の円と合うか、ジャンプでよけられるか)。

### 2026-10-31 ステージ1(Ch1、Cyberpunk Megapolis)
- **設計・作り方・直し方は `../tools/CyberStage/ステージ1_設計.md`**。Ch1 の間取り図の順番で21区画・全長約490m。フック(ワイヤー)の3か所は壁走りの連続・壁蹴りの縦穴に置き換えた。
- Unity(`ninja_motion`)に Cyberpunk Megapolis(Built-in 版のみ、HDRP/URP のサブパッケージは入れていない)を入れ、`Assets/Editor/CyberStageTool.cs` で組み立て → 書き出し。
  床・壁・壁走りの壁・斜面・コンテナ・ピラミッドは自前の箱、建物・小物・背景のビルはアセットのプレハブ。当たり判定・壁ゾーン・エリアは導線の数値から作る。
- 壁走り: (作り直し)最初は向かい合う壁の間4mで蹴り分ける形だったが狭すぎたので、**デモステージと同じ「通りの幅14mのまま、14〜16mの溝の片側に看板の壁」**にした。
  溝②は途中に足場を置いて壁走り2回。溝の下は通り(y=-7)で、落ちたら斜面で手前に戻る。縦穴は2か所とも奥行き8m、向かい合う壁の間は2.5m(デモは3m。ShaftHalfWidth)。
  probe で通り道を2mおきに調べ、床の無い所が無いことを確認した。
- (追記)14〜16m の溝はまだ届かなかったので**溝を8m**にした(溝②は 8m+途中の足場+8m)。溝の下の通りは y=-4。
- (追記)**地下鉄の駅(地下ゾーン)**を追加: 落書きの路地のあと階段で8m下り、ホーム(z176〜198、y=-8)を抜けて階段で看板の通りへ上がる。暗い通路・吹き抜けのテラスはやめた。
  アセットの Metro の部品(柱・天井の照明・壁・案内板・ベンチ・点字ブロック・車両・線路・トンネル)。見張りの敵(剣2+銃1、group B、背中を向けている)は大門の敵と同じフェーズ3。
- (追記)ピラミッドは2つともやめ、台(10×10m)＋アンテナをパイロンの目印にした。ボスは広場の奥のパイロンの手前(z=462)。
- (追記)見た目の隙間: 建物の列ごとに足元の地面と奥の壁(建物の間から空が見えないように)を自動で敷き、はみ出す建物は置かないようにした。部屋・谷・ボス広場の建物を床の高さ(y=1)に合わせた。
  ゲームと同じライト(scratchpad の preview_cyber)で通り道に沿って約40枚撮って確認した。
- (追記)アンテナの目印は変だったので**ピラミッドに戻した**(広場の奥・ボス広場の奥)。
- (追記)NG4 Ch1 の作りを調べ直した(設計メモの「NINJA GAIDEN 4 Ch1 の作りから学んだこと」)。それに合わせて**壁走りを3回→7回**にし、どれも渡らないと先に進めないようにした:
  ぬれた通り(縦穴の後の2連続)と鉄格子の通路(ボス前)を「崩れた道」にして溝を2つずつ足した。まわり道できる所は見えない壁でふさいだ。
- (追記)広場を幅28mに狭め、ピラミッド(一辺12m)を広場の奥の左に置いて後ろの中庭を消した。通らない下の通りも消した。
  溝は8mのまま(ダッシュジャンプで約6.5m跳べるため)、溝のまわりの通り道を壁の横の5mに狭めた(`NarrowBlock`)。
- (追記・作り直し)「ずれてきた」ので**ステージ1を作り直した**。デモ・列車ステージ(真っすぐな一本道、区画の役割がはっきり、ギミックは区画のつなぎ目だけ)をまねて、
  Excel の Ch1 間取り図の区画(1-01〜1-29、寄り道を除く)を順番どおりに +Z の一本道でつないだ。地下鉄・下の通りはやめた。配管渡り(1-13)は壁走りに変えた。
  壁走り7回・縦穴2か所。区画の表は `../tools/CyberStage/ステージ1_設計.md`。前の版のツールは scratchpad にだけ控えがある。
- (追記)細部と色: デバッグっぽい光る線(H・床の線・枠)をやめ、歩道と縁石・マンホール・建物の隙間の埋め・袖看板を足した。書き出しで夜の色にし、窓・看板の明かり(発光マップ)をテクスチャに焼き込んだ(前は材質全体を光らせていて白っぽかった)。
  ゲーム側は StageInfo::useNightFog でステージ1だけ暗い青のフォグ(Stage.cpp)。MSBuild(Debug x64)は通った。詳しくは設計メモの「見た目の決まり」。Unity の組み立ては Unity MCP の script-execute で `CyberStageTool.BuildShotsExport()` を呼べば、画面を前に出さなくてよい。
  壁走りできる壁は全部「黒い看板＋太い水色の枠＋進む向きの矢印＞＋支柱」(`RunWall`)、溝の縁は黄色い光る線(`GapEdge`)。
- (追記)広場の出口(z132〜140)に**壁蹴りの縦穴(高さ6m)**を足し、その先のぬれた通り〜落書きの路地〜妖魔の部屋〜水槽の通路を1段上(`WetY=6`、土台の上)にした。ファンの穴から看板の通り(y=-4)へは10mの飛び降り。縦穴は3か所。Unity が閉じていても `Unity.exe -batchmode -projectPath ninja_motion -executeMethod CyberStageTool.BuildShotsExport -quit` で書き出せる。
- (追記)**当たり判定を見た目の物の子(〜_Col)にした**。見た目を動かす・回す・大きさを変えると当たり判定も付いてくる(168個)。見えない壁(65個)だけは今まで通り CyberStage_Collision。書き出しは緑のマテリアル(CollisionPreview)で見た目/当たり判定を見分ける。子の箱はシーンでクリックしても選ばれない(ヒエラルキーからは選べる)。古いシーンは「Attach Collision To Visuals」で移せる。
- (追記 11/01)**シーンはユーザーが Unity で調整済み。もう Build / BuildShotsExport で作り直さない**(調整が消える)。変更は開いているシーンに足して保存 → `CyberStageTool.Export()` だけ。ぬれた通りの先(z168〜190)を壁走り2連続にした(`AddWetWallRun`。シーンにはもう入っているので2回は呼ばない。範囲の床・門②・小物を消し、溝2つ・壁走りの壁2枚・ふさぎ・戻りの斜面を置く。z168の敵はz161へ)。壁走りは9回。
- (追記 11/01)**溝の区画(14_Trench)を連続壁走りにした**: 幅4mの通路の右の壁(z322〜342)→ 蹴る → 左の壁(z334〜353)。足場を消した(`TrenchChannel`、シーンへは `ReworkTrenchInScene` で1回だけ適用済み)。**ゲーム側も直した**: 壁走りキックから次の壁に張り付く条件がアニメのフレーム≥23 だったが、ジャンプアップのアニメは21.6Fで止まるので一度も張り付けなかった → 状態に入って6フレーム後から張り付けるようにした(PlayerStateWallRunKick)。落下中(PlayerStateFall)も壁走りゾーンの壁に当たってスティック入力があれば壁走りへ。MSBuild(Debug x64)は通った。計算では右の壁から蹴ると約20フレーム・前に約3.5mで左の壁に届く。
- (追記 11/01)**鉄格子の通路(20_IronCorridor)も連続壁走りにし、回数を増やした**: 左(z440〜460)→ 右(z452〜472)→ 左(z464〜484)の3枚・蹴り2回(溝の区画は2枚・蹴り1回)。足場を消して溝 z444〜480(底 y1、手前に戻る斜面)。z482の敵は着地点の先の z488 へ(`CorridorChannel`、シーンへは `ReworkCorridorInScene` で1回だけ適用済み)。
- (追記 11/01)**ボス前に連続壁走り4枚(蹴り3回)を足した**(区画 23_FinalRun、z538〜590)。左 z538〜558 → 右 z550〜570 → 左 z562〜582 → 右 z574〜590。場所を空けるため、社④・ボス広場・奥の背景のビル・Area_Boss・ボスを52m奥へずらした(社④ z590〜、ボス広場 z602〜638、ボス z624)。ずらしは位置だけなので中身の調整はそのまま。`AddFinalRun`(Build の最後でも呼ぶ。シーンへは1回だけ適用済み)。
- (追記 11/01)ステージ1のボスを**キングメカ(BossEnemyKingmech)**にした(海賊 R1 から変更。位置 z624・フェーズ13・Idle はそのまま)。シーンの敵と Enemies005.csv、ツールの BuildValleyAndBoss を変更。
- (追記 11/01)**導線の明かり**: ツールに `StageLight`(電球＋床の光のたまり＋Unity の点光源)と `FloorGuide`(床の誘導灯)、パレットに「明かり(導線)」「床の誘導灯」を足した。書き出しで点光源を `data/Stage/Lights/Stage005.csv`(kind,pos,色,range,intensity。単位はゲームの cm)に出す。`AddGuideLights` で 広場→縦穴・連続壁走りの入口3つ・ボス広場の入口に置いた(7灯＋誘導灯11)。**ゲーム側でライトを点ける処理はまだ**(CSV を読んで近い数個を点ける予定)。シーンは未保存の変更があったので保存していない(ユーザーが Ctrl+S)。
- (追記 11/01)**ゲーム側の点光源(案A: DxLib の標準のライト)**: `Stage/StageLights.h/.cpp`(vcxproj/filters に登録)。`Stage::GameInit` で `Lights/Stage%03d.csv`(番号は enemySpawnNumber)を読み、
  `SceneMain::NormalUpdate`(BattleManager の後)で `m_stage->GetLights().Update(プレイヤーの位置)`。プレイヤーに近い順に点光源へ割り当て、`m_activeDistance`(4000)の端 `m_fadeDistance`(1000)でだんだん暗くする。
  DxLib の標準シェーダーで同時に効くライトは6個(`DX_D3D11_COMMON_CONST_LIGHT_NUM`)。平行光が3個(SceneMain・Camera・TempTopLight。**Camera のライトはステージより後に作られる**)なので、点光源は**最初の Update で「6 − 今点いている数」だけ作る**(今は3個)。
  F2 の ImGui「Stage Lights」で Enable・Color Scale(3)・距離・Falloff を変えられる。MSBuild(Debug x64)は通った。
  **結果: ほとんど効かない**。preview(scratchpad の preview_lights.exe、ゲームと同じライト)で比べると、拡散0.1の材質では Color Scale 25 でも少し明るくなるだけで、範囲の端で円がくっきり切れる。
  ステージの拡散を0.4(環境0.6)にしても、壁が白っぽく照らされるだけで色はほとんど出ない(DxLib がライトの合計を1で抑えているらしい)。導線は今のところ床の光のたまり(見た目)のほうがはっきりする。
  本物の色付きの光にするなら案B(`ModelShaderManager` に明かり用のピクセルシェーダーを足し、定数バッファで明かりを渡す。ステージ・プレイヤーも DrawModel で描く)。
  血殺のフォグが描画のたびに `MV1SetDifColorScale(stage, 1)` に戻すので、ステージの拡散を上げるならゲームではなく書き出し(`convert.exe flat` の kFlatDifRate)で変えること。
- (追記 11/01)**案B: 明かり用のシェーダーにした**(上の DxLib の点光源はやめた)。
  - `Render/Shader/StageLightPS.hlsl`(vcxproj では None): テクスチャの色 × Σ(明かりの色 × (1−距離/届く距離)² × 面の向き)。面の向きは裏側も `wrap`(0.2)だけ照らす。遠くはフォグの距離に合わせて薄くする。
    頂点シェーダーは今の `MV1VertexShader.hlsl`(WorldPosition / WorldNormal を使う)。BUMPMAP のときは入力の並びが変わるので、ピクセルシェーダーも BUMPMAP 付きを別にコンパイルしている。
  - `ModelShaderManager`: `SetStageLights(明かり, フォグの始まり, 終わり, wrap)` で定数バッファ(b4、最大8灯 `kStageLightMax`)を更新、`DrawStageLight(model)` で**いつもの描画の上に加算でもう1回描く**(DxLib のライト・フォグはいつもの描画のまま)。
    `SetDrawBlendMode` はモデルの描画に効かないので、全マテリアルを `MV1SetMaterialDrawBlendMode(ADD)` にして描き、戻す。Z は書かない(同じ深さに重ねる)。頂点シェーダーの無い頂点タイプのメッシュは光を足さない。
    `DrawModel` は黒くするモードでなければ `MV1DrawModel` → `DrawStageLight`(敵・敵の武器・部位)。ステージ(`Stage::Draw`)・プレイヤー・プレイヤーの武器も呼ぶようにした(Player / PlayerWeapon の `MV1DrawModel` を `DrawModel` に)。
  - `StageLights`: CSV を読み、プレイヤーから `m_activeDistance`(4000)以内の近い順に最大8灯を `SetStageLights` に渡す。ナイトフォグのステージはフォグの距離(1500〜9000)を渡す。F2 の「Stage Lights」で Enable / Color Scale(3) / 距離 / Wrap。
  - 明かりが無いステージ(CSV が無い)は何もしない(`m_stageLightNum` が0なら `DrawStageLight` は何もしない)。
  - (追記)壁蹴りの縦穴3か所すべてにオレンジの明かりを2つずつ(`AddShaftLights`、シーンへは1回だけ適用済み・Build の最後でも呼ぶ)。明かりは9灯(暖色)＋3灯(水色)の12灯。シーンは未保存のまま(ユーザーが Ctrl+S)。
  - (追記)**進むルートに街灯を29本**(新しく26本＋スタートの路地・広場の今ある3本に明かり)。`StreetLamp(根元, 腕の向き)` はアセットの `CP_Street_Lamp_02` を置いて、頭(根元から腕の向きに2.6m・高さ4.9m、プレハブのライトの位置)に暖色の StageLight(半径4.5)を街灯の子として付ける。
    プレハブには Unity のライトが元から入っているので、明かりの有無は子の `StageLight_` で見る(書き出しも `StageLight_` だけ)。明かりは全部で41灯。**シェーダーに渡す数を8→16にした**(`kStageLightMax` と StageLightPS.hlsl の `LIGHT_MAX`)。シーンは保存済み。MSBuild(Debug x64)は通った。
  - (追記)街灯の見直し(`RetuneStreetLamps`、1回だけ適用済み): 街灯の頭の電球の箱(Bulb)を消した(`StageLight(..., bulb:false)`。アセットに電球があるため)、腕が道の外を向いた4本(スタートの路地 z8・広場2本・ぬれた通り z143 の元からある街灯)を削除(**スタートの路地 z8 の1本はその後、同じ根元(3.9,0,8)で腕を道の内側に向けて置き直した**)、
    柱＋箱の明かり(ぬれた通り z142・ボス広場の入口2本)を街灯に置き換え、**戦う場所の街灯を `Dim`(淡い白 0.65,0.75,0.95・強さ0.9)**にした(`BattleSections`。ぬれた通りの z150 より手前は導線なので暖色のまま)。明かりは Warm15・Dim20・Cool3。シーンは未保存(ユーザーが作業中だったため)。
  - preview(scratchpad の preview_shader.exe、同じシェーダー)で、ちらつき無し・溝の入口の壁と床に水色、縦穴のレンガにオレンジの光が乗ることを確認(強さ3。6は強すぎ)。MSBuild(Debug x64)は通った。**ゲームでの確認はまだ**(重さ: ステージ約47万三角形をもう1回描く、キャラが照らされる見え方、血殺中)。
- (追記)**ステージはユーザーが自分で作ることになった**。Unity に日本語の部品パレット `Assets/Editor/CyberStagePalette.cs`(`Window > Cyber Stage Palette`)を作った:
  アセットを日本語の分類・サムネイル・検索・お気に入りで置く、ゲーム用の部品(床・壁走りの壁・縦穴・見えない壁・斜面・階段・溝の縁・コンテナ・ピラミッド・敵・エリア)をボタンで置く、表示切り替え・当たり判定・書き出し。
  使い方は `../tools/CyberStage/自分で作るときの使い方.md`。CyberStageTool の部品の関数は internal にしてパレットから呼んでいる(`PrepareEditing` で区画を選ぶ)。`New Empty Stage Scene` で空のシーンから始められる。
- (追記 11/02)**高架から広場への階段(z78〜92)で横に落ちる**のを直した: 左右の当たり判定の壁が y4 から上だけで、階段の下の半分(z約86〜91)では横に抜けていた。
  `CyberStageTool.FixUpperStairsWalls`(1回だけ適用済み)で x±3.6・y-1〜4.5・z76〜92 に壁を足した。Unity が閉じていたので batchmode で保存済みのシーンに足して保存 → Export。
  DxLib で水平の線を引いて、z87〜90 でも左右 ±310 で壁に当たることを確認(scratchpad の preview/probe_side)。
- ゲーム: `StageType::Cyber`(ステージセレクトの4番目「ステージ1」)、`AsyncData::CyberStageModel / CyberStageColModel`(System で読み込み・解放)、
  データは `data/Stage/CyberStage/`・`Enemies005.csv`・`WallZones/Stage005.csv`・`PhaseAreas/Stage005.csv`・`PhaseFlow/PhaseStage005.csv`。
- 確認: MSBuild(Debug x64)でビルドは通った。DxLib で mv1 を描いてテクスチャが出ること、probe で床の高さ(原点 0・上の足場 800・着地 -200/-500 など)は確認。
  **ゲームでの確認はまだ**(壁走りで本当に溝を渡れるか・敵の位置・エリアの位置・重さ。見た目は約59万三角形)。

---

### 2026-11-02 プレイヤーを法線マップ・遮蔽・光沢つきで描く(CharacterLook)
- 最初は `Downloads/LooksLikeUnity_IdaFaber_Dxlib.zip` の Mv1LikeUnity(IdaFaber の SK_VEX を Unity HDRP と同じ見た目で描く一式)を入れたが、**とても重く**(4096 の画像19枚・毎フレーム画面をまるごとコピー・HDRP の光の計算)、
  骨を写すやり方(SK_VEX_01.mv1 に Player03 の骨の行列を写す)では**光の当たり方が原点から引っ張られる**ようになったので、**外した**(Mv1LikeUnity.h・シェーダー・SK_VEX_01 のフォルダは削除)。
- 代わりに**自作の軽いシェーダー**で、Unity らしさの要点(法線マップ・遮蔽・光沢)だけを作った。今の `Player03.mv1` をそのまま描く(骨を写さない)。
  - `Render/Shader/CharacterLookPS.hlsl`(1回で描く): テクスチャの色 × 色味 → 法線マップ → マスク画像(G 遮蔽・A なめらかさ・R 金属)→ 平行光(拡散＋GGX の光沢)＋空と地面の環境光＋ふちの光＋ステージの明かり。
    **Player03 には接線のデータが無い**ので、法線マップの向きは ddx/ddy(隣のピクセルとの差)から作っている(ApplyNormalMap)。Player03 と SK_VEX は同じメッシュなので UV も同じで、zip の画像がそのまま合う。
  - `Render/CharacterLook.h/.cpp`: `Load(モデル, CSV)` でマテリアル名の先頭が一致する行の画像(t1 法線・t2 マスク)と強さを用意、`Draw(モデル)` でメッシュごとに b5(光とマテリアルの値)を書いて描く。不透明 → 半透明(髪・まつげ)の順。
    読めなかったとき・`Settings().isEnable` が false のときは今まで通り `ModelShaderManager::DrawModel`。光の設定は `CharacterLook::Settings()`(全キャラ共通)、F2 の「Character Look」で変えられる。
  - `ModelShaderManager`: `CharacterLookPS.hlsl` を2つ(BUMPMAP 有り/無し)読む、`BindStageLights()`(明かりの定数バッファを b4 に)、`IsInit()`。Init で明かりの数を0で入れておく。
  - データ: `data/Player/Look/`(zip の法線・マスク画像8枚を2048に縮めたもの、約29MB)と `PlayerLook.csv`(Shift-JIS。マテリアル名の先頭・画像・強さ・切り抜き・色に掛ける・後で描く)。強さは zip の `SK_VEX_01_Materials.txt` の値。
    髪は法線マップ無し(付けると毛の向きが乱れて暗くまだらになった)・色を1.5倍(元の明るさに近づける)。目は法線マップ無し。
  - `Player`: `m_look`(CharacterLook)を持ち、コンストラクタで `Load`、Draw で `m_look.Draw(m_modelHandle)`。ステージの明かりはシェーダーの中で足す(重ね描きはしない)。
- preview(scratchpad の preview_look.exe。ゲームの ModelShaderManager.cpp / CharacterLook.cpp をそのままビルドしたもの)で、夜の路地・街灯の下で確認。街灯の光の位置はずれない。1回の描画の CPU は約0.15ms。MSBuild(Debug x64)は通った。
  **ゲームでの確認はまだ**(重さ・アニメ中の見た目・光の強さ)。ほかのキャラにも同じ CSV を作れば使える。

### 2026-11-02 カクつき対策
- **計測**: `Main/FrameProfiler`(シングルトン)。`BeginFrame` → `Mark(名前)` → `EndFrame`。20ms を超えたフレームは内訳を `Log/FrameSpikes.txt`、60フレームごとに区切りごとの平均/最短/最長を `Log/FrameStats.txt`(どちらも起動ごとに作り直し)。
  `PERIOD` は前のフレームの始まりからの間隔(待ちも含む)。F2 の「Frame Time」でグラフと今のフレームの内訳。
  区切り: Application(Update / Draw(rest) / ImGui / Flip)、SceneMain の更新(Upd:Before / Player / Enemy / Collision)と描画(Draw:Bg / Stage / Enemy / Player / Effect / UI)。
  **起動の引数 `-bench`** でステージ1にそのまま入り、660フレーム(11秒)動かして終わる。測った結果: 1フレームの処理は Debug・Release とも平均約1.6ms(重さの問題ではなかった)。
- **戦闘中のカクつき = 画面に出すタイミングのずれ**: このPC(RTX 4060・59Hz)では **ScreenFlip の VSync 待ちが効いていない**(SetWaitVSyncFlag(TRUE) でも1フレーム約5ms で回った)。
  前の「VSync＋自前の16.67msの待ち」は実際には自前の待ちだけで、間隔は 16.70ms(少し長い)。モニターは 16.67ms なので約9秒に1回フレームが飛び、ティアリングも出ていた。
  → `Application`: モニターが 58〜62Hz なら **`WaitVSync(1)` でモニターの更新を待ってから ScreenFlip**(間隔が 16.67ms にそろう)。それ以外のリフレッシュレートなら今まで通り自前の待ち。ScreenFlip の VSync 待ちは切った。
  確認用に `-pace=busy`(自前の待ちだけ) / `-pace=both`(前のやり方) / `-pace=wait` で切り替えられる(`Application::PaceMode`)。処理が16.7msを超えると次の更新まで待つので、そのフレームは33msになる。
- **縦穴の床(オレンジの光)がちかちかする = 明かりの重ね描きの深さのずれ**: 2回目(自作の頂点シェーダー)と1回目(DxLib の標準)で深さの計算がほんの少し違い、光が乗ったり乗らなかったりしていた(ずらし0で約17万ピクセル抜けていた)。
  → 重ね描きのときだけ `MV1SetZBias(モデル, -4000)`(`m_lightPassZBias`。ふだんのカメラ ニア100 で抜けが無くなる値)と `MV1SetWriteZBuffer(FALSE)`、終わったら戻す。
  少し手前の物(足元)にも光がはみ出すので、**SceneMain の描く順番を「ステージ → 敵 → プレイヤー」にした**(前は敵 → ステージ。キャラを後に描いて上書きする)。
- **明かりの重ね描きを、明かりが届く所だけにした**: 前はステージ全体(約47万三角形)を毎フレーム2回描いていた。
  `Stage::GameInit` でメッシュごとの範囲(`MV1GetMeshMin/MaxPosition` ＋ずらし)を覚え、`Stage::Draw` で `ModelShaderManager::IsNearStageLight`(箱と明かりの球の判定)が通るメッシュだけ `DrawStageLightMeshes`。
  キャラの `DrawStageLight` は、モデルの位置の周り(半径400)に明かりが無ければ描かない。
- 毎フレームの配列の作り直しをやめた(`ModelShaderManager` の m_blendBuffer / m_meshBuffer、`StageLights` の m_nearBuffer / m_paramBuffer、`Stage` の m_litMeshes)。
- Debug・Release(x64)ともビルドは通った。**ゲームでの確認はまだ**(カクつき・床のちかちかが消えたか)。
- **(更新)重ね描きをやめて1回で描くようにした**: ずらし(-4000)でも床のちかちかが残り、さらに**ステージの後ろの物が透けて見える**ようになったため。
  - `Render/Shader/LitModelPS.hlsl`(vcxproj では None): DxLib のいつもの光(b0 の共通の定数バッファから、平行光・マテリアル・フォグ)＋ステージの明かり(b4)を1回で計算する。
    フォグは頂点シェーダーが計算した `Fog.x * Fog.y` を使う。1回で描くので深さのずれ・ずらしは無い。
  - `ModelShaderManager::DrawModel`: 黒くするモード → 黒い PS、明かりが0個 → `MV1DrawModel`、それ以外 → `LitModelPS`(ノーマルマップの頂点タイプは BUMPMAP 版)。`DrawModelWithShader` に bump 用の PS の引数を足した。
  - `Stage::Draw` は `DrawModel(見た目のモデル)` だけ。`DrawStageLight` / `DrawStageLightMeshes` / `IsNearStageLight` / ずらし / メッシュの範囲 / `StageLightPS.hlsl` は削除。
  - preview(scratchpad の preview_lit.exe)で、明かりが無いときの見た目が DxLib の標準の描画とほぼ同じ(平均の差 2.5/765)、同じ絵を2回描いて差が出ないことを確認。CPU は Draw:Stage 約0.15ms。
- **(更新)待ち方**: `-pace=dwm`(ScreenFlip の後に `DwmFlush`)を足して比べたが、`WaitVSync` とほぼ同じ(間隔 平均16.68・最短約14.5・最長約19ms、33ms のフレームは無し)なので、既定は WaitVSync のまま。
  CPU 側で見る限りフレームは飛んでいない。まだカクつくなら F2 の「Frame Time」でスパイクが出ているか、それとも絵の動き(カメラ・アニメ・ヒットストップ)かを見て切り分ける。
- **(更新)「たまにカクッと止まる」**: ユーザーのプレイ(57秒)の記録では処理は約2〜3ms、20ms を超えたのは2回だけで、どちらも待ち(WaitVSync)が更新から約4ms 遅れて返ったもの(処理は軽い)。
  - 既定の待ちを **DXGI の `IDXGIOutput::WaitForVBlank`** にした(`PaceMode::VBlank`、`-pace=vblank`。ウィンドウがあるモニターの出力を `MonitorFromWindow` で探し、移ったら取り直す。取れなければ WaitVSync)。`-pace=wait` で前の WaitVSync。
  - **画面の更新との対応を数える**: `FrameProfiler::SetRefreshIndex`(`DwmGetCompositionTimingInfo` の cRefresh ＋ 経過時間から今の更新の番号)。1フレームで更新が1回以外進んだら「Refresh miss」(F2「Frame Time」)と `Log/FrameSpikes.txt` に `refresh +N`、FrameStats に REFRESH。
  - `-bench=3600`(フレーム数を指定)で60秒ずつ測ると、WaitVSync・WaitForVBlank とも Refresh miss 0・20ms超え 0〜2回で、はっきりした差は無かった。
  - **次**: ゲームでカクッとした瞬間に「Refresh miss」が増えるかを見る。増えない → 画面に出す所ではなく、ゲームの動き(カメラ・アニメ・スロー・敵の出現など)が原因。
  - ヒットストップの時間(`hitStopTime`)は攻撃のデータにあるが、どこからも使われていない(ヒットストップは今は無い)。

### 2026-11-03 列車ステージが重い気がする件・ステージに入るときの待ち
- ベンチに `-stage=番号`(StageType。列車=2)と `-pace=none`(待たない。GPU の時間も PERIOD に出る)を足した。例: `2026_winter.exe -bench=1500 -stage=2 -pace=none`。
- 遊んでいる間の重さ(Release、スタート地点の1フレームの間隔): デモ 0.35ms / 列車 0.47ms / ステージ1 0.40ms。**処理は重くない**。
  重く感じるのは、トンネルが +Z へ 20/F で流れ、プレイヤーも +Z へ進む(歩き12・ダッシュ18)ので壁に対して後ろへ下がって見えるせいだと思う。直し方(進む向きを逆にする / 流す速さを落とす)は未定。
- **ステージに入るときの待ち(約0.6秒)**: SceneMain::Init を測った(どのステージでも同じ)。
  プレイヤーの生成 約425ms(CharacterLook が `data/Player/Look/` の PNG 8枚・約29MB を毎回 LoadGraph している分がほとんどと思われる)、シェーダー 約175ms(`ModelShaderManager::Init` が毎回 D3DCompileFromFile。SceneMain のデストラクタで Terminate するので入るたびにコンパイルし直す)。
  ステージの MV1DuplicateModel・当たり判定の準備は 0.3〜0.6ms、データの読み込み 1.3ms、カメラ・UI 11ms。**MV1DuplicateModel が原因ではない**。
  - **対策した(SceneMain::Init 約620ms → 約16ms)**:
    - シェーダー: `Application::Init` のモデル読み込みの後で1回だけ `ModelShaderManager::Init`、解放は `Application::Terminate`。SceneMain のデストラクタは `ResetSceneState()`(黒モード・明かりを戻すだけ)。
    - 画像: `CharacterLook` が読んだ画像をパスごとに覚えて使い回す(`GraphCache`、解放は `ReleaseGraphCache` をアプリの終わりに)。
      `System::LoadAll` の非同期読み込みの中で `CharacterLook::PreloadGraphs("data/Player/Look/PlayerLook.csv")`(モデルと一緒に読む)。System.cpp の `kPlayerLookCsvPath` は Player.cpp の `kLookCsvPath` と同じにすること(違っても Load のときに読むだけ)。
    - 起動はシェーダーの分(約175ms)だけ長くなる。**ゲームでプレイヤーの見た目が前と同じかはまだ見ていない**。
- **戦闘中に少しカクつく(ステージ1)**: 5分のプレイの記録では、処理は0.1〜0.3ms・画面の更新の取りこぼし0回。フレームは落ちていないので、絵の動き(カメラ)を疑っている。
  - 切り分け用に、カメラの出来事を `Log/CameraEvents.txt`(起動ごとに作り直し、フレーム番号は FrameSpikes.txt と同じ)に書くようにした(`FrameProfiler::LogEvent`)。
    - `collision snap A -> B`: ステージとの当たり判定で一瞬で寄った(5以上)。`shake` / `fov punch`: 入ったとき。`state A -> B`: カメラのステートが変わった。
    - `JUMP`: カメラの1フレームの移動が前のフレームから20以上、または向きの回転が2°以上変わった。そのときのステート・寄った距離・シェイク・パンチ・タイムスケールも書く。
  - F2 の「Camera Check」(Release でも出る): Stage Collision / Shake / FOV Punch を個別に切れる、Log のオン・オフ、JUMP の回数。スイッチはシーンをまたいで残る(`CameraManager::Switch()`)。
  - 何もしないときは誤検知が出ないことだけ確認した。
  - (追記)ユーザーによると、カクッとしたときに F2 の「Frame Time」のグラフが乱れる → カメラではなくフレームの間隔のずれ。
    - `Flip` を `Wait`(WaitForVBlank の待ち)と `Flip`(ScreenFlip)に分けた。
    - フレームの間隔がモニターの1回分(`SetExpectedPeriod`、1000/リフレッシュレート)から3ms以上ずれたら、前のフレームの内訳を `Log/FrameSpikes.txt` に `frame N period Xms:` で書く。F2 に回数(Period jitter)。
    - F2「Frame Time」の「High thread priority」(または起動の引数 `-prio=high`)で、ゲームのスレッドの優先度を上げられる(待ちから戻るのが遅れるのを防げるか試す用)。
    - ベンチ(立っているだけ・60秒)ではずれは2〜3回だけで、優先度を上げても差は無かった。1回、`Update`(SceneMain の区切りの後: カメラ・UI・エフェクトなど)が20msかかったフレームがあった(frame 3539)。
    - **次: 戦闘してカクッとしたときの `period` の行で、どこが長いか(Upd:〜 / Draw:〜 / Wait / Flip)を見る**。

### 2026-11-04 カクつきの原因 = ImGui をゲームのウィンドウの外に出していたこと
- ユーザーのプレイ(Debug)の記録では、33ms になったフレームは**全部 `ImGui` の区切りが14〜29ms**(そのあと Wait が1回分まるまる待つ)。ほかの区切り・シェーダーは軽い。
  - 外に出した ImGui のウィンドウ(Frame Time・Camera Check・Stage Lights・Character Look・Camera Debug など、ゲームのウィンドウからはみ出したもの)は1つずつ OS のウィンドウになり、毎フレーム Present する。それがたまに1フレーム近く止まる。
  - Debug ビルドは F2 の表示が最初からオンなので、普通に遊んでいてもカクついていた。F2 の「Frame Time」でカクつきを見ようとすると、それ自体がカクつかせていた。
  - **シェーダーは原因ではない**: Release の `-pace=none` でステージ1の1フレーム(GPU 込み)は約0.5ms。
- 測った結果(Debug・`-bench`・ステージ1のスタート地点・F2 表示あり):
  - 外に出す: 25秒で33msのフレームが 1〜25回、ImGui の区切りは平均約3ms。
  - 外に出さない: 33msのフレームは0回(3回測った)、ImGui は平均約0.2ms。
  - 画面そのもの(Desktop Duplication で DWM の更新を記録する scratchpad の dupmon.exe)でも、外に出さなければ約22秒×5回で1回分以上あいた更新は0回。
  - 試してだめだったもの: 外のウィンドウをフリップモデル(`ImGui_ImplDX11_SetSwapChainDescs`)にすると**ゲームが固まった**(2回とも)。2フレームに1回だけ描くと逆に毎回止まる。`SetMaximumFrameLatency(16)` は減るが0にならない。
  - 画面を出す順番(待ってから出す)と DWM の取り合いも疑ったが、画面の更新は乱れていなかったので順番はそのまま。
- **直したこと**:
  - `imguiApp::Init`: `ImGuiConfigFlags_ViewportsEnable` を最初は入れない(ImGui のウィンドウはゲームのウィンドウの中だけ)。
  - F2「Frame Time」に「ImGui windows outside (stutters)」のチェック。入れると今まで通り外に出せる(その間はカクつく)。起動するたびにオフに戻る。
  - 外に出していたウィンドウは、初めて起動したときゲームのウィンドウの端(右下など)に寄って出る。ドラッグで置き直す。
  - **Refresh miss の数え方**: DWM の `cRefresh`(画面の合成の回数)はモニターが2台点いていると1回の更新で2つ進み、毎フレーム「miss」になって `FrameSpikes.txt` に毎フレーム書いていた。
    前のフレームからの時間 ÷ 更新1回分の時間 で数えるようにした(`Application::GetRefreshIndex`)。このPCはモニター2台(上下に並んでいる)。
- Debug・Release(x64)ともビルドは通った。ベンチで外に出す→戻すの切り替えも確認した(戻すと外のウィンドウは消え、ImGui の区切りも0.2msに戻る)。**実際に遊んでの確認はまだ**。
- (追記)**ステージの明かりで、届かない明かりはピクセルごとに計算しない**ようにした(`LitModelPS.hlsl` / `CharacterLookPS.hlsl`)。
  - 前から CPU 側(`StageLights::Update`)はプレイヤーから4000以内の近い16個に絞っていたが、シェーダーは画面の全ピクセルで16個とも計算していた(届く距離は416〜720なので、ほとんどは結果0)。
  - 距離の2乗 >= 届く距離の2乗 なら `continue`。届かない明かりの結果はもともと0なので見た目は同じ。
  - fxc で4通り(2ファイル × BUMPMAP 有り/無し)のコンパイルは通った。Release `-pace=none` のスタート地点の1フレームは前後とも約0.63ms で差は見えなかった(そもそも GPU が詰まっていないため)。

### 2026-11-04 プロセスのメモリ(約4GB)
- 測った値(`-bench`、ステージ1): ピーク約3.8GB・プレイ中約3.4〜3.5GB(Debug・Release とも同じ。Debug のヒープのせいではない)。このPCはメモリ32GBなので、カクつきの原因ではない。
- 内訳: ほぼ全部 `System::LoadAll`。1つ読むごとにメモリを記録して測った(一時コード、今は消してある)。モデルのファイルは小さい(最大9MB)が、**テクスチャを読むと展開されて大きくなる**。
  - DxLib は画像の元データをデバイスロスト時の復元用にメモリに残していて、全部で約0.8GB(`SetUseGraphBaseDataBackup`)。
  - **プレイヤー(Player03.mv1)が一番大きい**: テクスチャ6枚のうち4枚が 4096×4096(`data/Player01.fbm`)。控えなしでも855MB(テクスチャ無しで読むと163MB)。アニメ(95本、キーは約4MB)・シェイプ(0個)は関係ない。
  - 控えなしでの大きさ: 海賊ボス一式514MB(本体は26万三角形で、メッシュだけで約260MB)、ステージ1 426MB、列車ステージ一式239MB、Kingmech一式138MB、プレイヤーの法線・マスク112MB、刀2本106MB、雑魚敵ぜんぶ約90MB、エフェクトぜんぶ約30MB。
- **直したこと**: `Application::Init` の DxLib_Init の前で `SetUseGraphBaseDataBackup(FALSE)`。ステージ内 約3.4〜3.5GB → 約2.7〜2.8GB、ピーク 3.8GB → 約3.1GB。
  - デバイスロスト(ドライバーのリセットなど)のときに画像が自動で戻らなくなる。D3D11 のウィンドウモードではほぼ起きない。
- (追記)**プレイヤーのテクスチャ4枚を 4096 → 2048 に縮めた**(`data/Player01.fbm` の T_CYBER_NG_CLOTHES_BaseColor_01 / T_BODY_F_BaseColor_Tattoo / T_HEAD_F_BaseColor_14_02 / T_HAIR_STRAIGHT_18。目・まつげは元から2048・1024)。
  - 縮め方は 2×2 の平均(GPU のミップマップの1段目と同じ)。透明度は色と別に平均したので、髪の透明な所の色はそのまま。元の画像は git の HEAD にある。
  - Player01.mv1 / Player02.mv1 も同じ画像を使っているが、ゲームでは読んでいない。
  - Player03 だけで読んだとき 869MB → 319MB。ゲーム全体ではステージ内 約2.7〜2.8GB → 約2.35〜2.5GB、ピーク 約3.1GB → 約2.7〜2.85GB。
  - DxLib の標準の描画で全身・顔のアップ・横・後ろを撮って比べた: 全身は最大 1/255、顔のアップでも平均 0.04/255・最大 11/255 で見分けられない。**CharacterLook のシェーダーでの見え方はゲームでまだ見ていない**。
- (追記)**ステージごとに読むようにした**(`System::LoadAll` をやめた)。
  - `System::LoadCommon()`(起動時、`Application::Init`): プレイヤー(モデル・刀2本・法線/マスク画像)とエフェクト(スキル・血しぶき)。
  - `System::LoadStage(StageType)`(`SceneMain::Init` の最初): ステージのモデル(テスト/デモ/列車/ステージ1で switch)＋**そのステージの敵配置CSV(Enemies%03d.csv)に出てくる敵の分**(`LoadEnemy(EnemyType)`)。
    ソードマンはデバッグの敵出し(F)と、配置の無いテストステージで使うのでいつも読む。Kingmech のミサイルのエフェクトは Kingmech と一緒に読む。
  - 別のステージに入るときは前のステージの分を全部消してから読む(`ReleaseStage`)。同じステージに入り直すときは何もしない(0ms)。
  - 敵の種類と読むモデル: Swordman=本体・左腕・頭 / Gunner=体・銃・盾なし左腕・頭 / Bazooka=ガンナーの体・RPG7・盾なし左腕・頭 / 海賊R0=本体・剣・左腕・頭 / 海賊R1=R0＋背中の腕2本 / Kingmech=本体・ガトリング・ミサイルのエフェクト3つ。
    **新しい敵の種類を足したら `System::LoadEnemy` にも足すこと**(足さないとモデルが -1 のまま)。
  - **同期で読む**: 非同期だと、ステージセレクトの Now Loading の間(1フレームに1回しか ProcessMessage を呼ばない)は何倍も遅かった(Release でステージ1が 8.6秒)。
    ステージセレクトは真っ黒になったら「Now Loading...」を1回出し(`LoadingDraw`)、次のフレームで `ResetScene<SceneMain>` → Init の中で読む(その間は画面が止まる)。
  - 読む時間(Release): デモ 約1.5秒 / 列車 約1.0秒 / ステージ1 約1.5秒。
  - メモリ(Release、ステージ内): テスト 0.88GB / デモ 1.72GB / 列車 1.29GB / ステージ1 1.57GB(前は全部読んで 2.35〜2.5GB)。ピークも最大 1.72GB。
  - 確認: Debug・Release ともビルドは通った。4ステージとも `-bench -stage=N` で最後まで動いた。一時コードで、途中で別のステージに入り直す(デモ→ステージ1、ステージ1→列車、列車→デモ、同じステージ)・ステージセレクトから自動で決定して入る、も確認した(読んだモデル・エフェクトは全部有効)。
    **実際にステージセレクトで選んで遊ぶ確認はまだ**(ボスは後のフェーズで出るので、ベンチでは出していない。モデルが読めていることだけ確認した)。
- 調べるのに使ったツールは scratchpad だけ(modelinfo.exe: mv1 ごとのメモリの増え方・テクスチャの解像度・アニメのキー・シェイプを出す)。
- (追記)**F2「Frame Time」の FPS の下にバーを2本足した**(`FrameProfiler::DrawLoadBar` / `DrawMemoryBar`)。
  - CPU: 「Wait」より前の区切りを並べたもの。バーの端 = 1フレーム分(`m_expectedPeriodMs`)。青 = Upd〜 / 緑 = Draw〜 / 紫 = それ以外(ImGui)。1フレームを超えたら数字が赤。
  - Mem: プロセスのメモリ(プライベート。VS の「プロセス メモリ」と同じ)とピーク。バーの端 = 4GB(`kMemoryBarMaxGB`)。
  - Debug・Release ともビルドは通った。Debug でステージ1を撮って見た(CPU 1.8 / 16.9ms、Mem 1.42GB・ピーク 1.64GB)。

### 2026-11-04 シェーダーの重さ
- **測った結果、シェーダーは重くない**(このPCは RTX 4060 Ti / i7-13700F)。一時コード(D3D11 のタイムスタンプで描画ごとの GPU 時間)で、`-bench -pace=none` を3ステージで測った。
  - GPU は1フレーム全体で 0.2〜0.45ms(60fps の 16.7ms の 3% 以下)。ステージ1: ステージ 0.28 / 敵 0.06 / プレイヤー 0.10ms。
  - 自作シェーダーをやめて DxLib の標準で描いても GPU は 0.01〜0.03ms しか減らない。ステージ用のピクセルシェーダーを「テクスチャの色だけ」にしても 0.29 → 0.27ms。
    → 重さのほとんどは三角形の数など(ステージ1は 768 メッシュ・約49万三角形、海賊ボス 26万、プレイヤー 9.5万)で、どの描き方でも同じ。
  - CPU も描画の区切りは Release で 0.01〜0.06ms、Debug で 0.02〜0.07ms。1フレーム全体で Release 約0.6ms / Debug 約1.8ms。
- それでも軽くしたこと(見た目は同じ):
  - ステージの明かりの「届く距離の2乗」と「1/届く距離」を CPU(`ModelShaderManager::SetStageLights`)で計算して渡す(`g_LightPosRange.w` = 2乗、`g_LightColor.w` = 逆数)。
    シェーダーは届く明かり1つごとに sqrt 1回 + 割り算4回 → rsqrt 1回(`LitModelPS.hlsl` / `CharacterLookPS.hlsl`)。明かりの色は足してからテクスチャの色を1回掛ける。
  - `CharacterLookPS.hlsl`: フレネルの `pow(x, 5)` を掛け算に。
  - (ついでの修正)ふちの光の `pow(1 - nv, ...)` は nv が 1 を少し超えると負の数の pow で NaN になり、プレイヤーに黒い点が出ていた → `saturate` を付けた。
  - 同じフレームの絵で比べた: 変わったのはプレイヤーの数十ピクセル(黒い点が直った所)だけ。ほかは最大 1/255。GPU 時間の差は測れる大きさではない。
- **気づいたこと(未対応)**: 自作の頂点シェーダー(`MV1VertexShader.hlsl`)は FOG_LINEAR などのマクロを付けずにコンパイルしているので `Fog.x` がいつも 1。
  明かりのあるステージ(今はステージ1だけ)は `LitModelPS` で描くので、**ステージ1の夜のフォグ(`useNightFog`)がかかっていない**。直すならVSで `g_Common.Fog.Mode` を見て計算する。
- (追記)**三角形の数の対処を調べた**(一時コード・scratchpad の meshinfo.exe。今は消してある)。
  - 裏面カリングは全部のモデルで入っている(両面のメッシュは0)。ここは何もできない。
  - DxLib の MV1DrawModel は画面の外のメッシュも全部描いている。ステージ1のスタート地点で8方向を見ると、画面に入る三角形は **7〜24%** だけ(768メッシュのうち約400)。
    一時コードで、毎フレーム メッシュの箱(ワールド座標で先に作っておく)を `CheckCameraViewClip_Box` で調べて `MV1SetMeshVisible` すると、
    ステージの描画の GPU 時間は ステージ1 0.128 → 0.085ms(-33%)、列車 0.091 → 0.077ms(-16%)。調べる CPU の時間はステージ1で約45µs(768メッシュ)。
  - モデルの三角形: プレイヤー 9.5万のうち髪(SK_CSF_F_HAIR_01)が 4.1万(43%)。海賊ボス 26万は小さい部品が多い(ベルトの銃 各1.06万、靴の球 1.5万、ひげ 1.3万、靴 1.8万)。
    キャラはいつも画面に入るので、減らすなら Blender の Decimate など。
  - このPCでは GPU に余裕がある(1フレーム0.45ms)ので体感は変わらない。GPU の弱いPC向けの対処。
- (追記)**ステージの、画面に映らないメッシュを描かないようにした**(`Stage::BuildMeshBoxes` / `CullMeshes`)。
  - 見た目のモデルを置いた後(`GameInit` / `TitleInit` の最後)に、メッシュごとの箱をワールド座標で1回作る(`MV1GetFrameLocalWorldMatrix` で8つの角を直して囲む)。
  - `Draw` で描く前に、箱が今のカメラの視界に少しでも入るか(`CheckCameraViewClip_Box`)で `MV1SetMeshVisible` を切り替える。**ステージのモデルを動かすようにしたら箱を作り直すこと**。
  - 一時コードでカメラを4方向に回して、消す処理あり・なしの絵を4ステージで比べた: ステージ1・列車・デモは同じ(最大 1/255)。テストステージは消す処理なしでも毎回絵が変わる(動きが毎回同じにならない)ので比べられなかった。
  - GPU(ステージの描画): ステージ1 0.128 → 0.085ms、列車 0.091 → 0.077ms。CPU(Draw:Stage): ステージ1で Release +0.03ms / Debug +0.05ms(768メッシュを調べる分)。

### 2026-11-05 プレイヤーの髪のポリゴンを減らした(`data/Player03.mv1` を入れ替えた)
- 髪(`SK_CSF_F_HAIR_01`、4.1万三角形)は細長い板207枚。204枚は 横4 × 縦16〜28マスのきれいな格子(残り3枚は同じ板が2枚重なっているので格子にならず、そのまま残した)。
- このPCに Blender は無く、手元の FBX(`2026_winter_Player_noY.fbx` / `AllAnimationPlayer.fbx`)にも今の髪は入っていないので、**mv1 だけから作り直した**:
  1. `MV1SaveModelToXFile(h, "x", MV1_SAVETYPE_MESH)` で .x に書き出す(頂点・法線・UV・ウェイトが全部テキストで出る)
  2. .x の髪の Mesh だけ書き換える: 板ごとに格子の座標を付けて、行・列を間引く(残した頂点は元の位置・法線・UV・ウェイトのまま)
  3. **同じ名前の Material を1つにまとめる**(DxLib が書き出した .x はメッシュごとに同じ名前の Material があり、そのまま読むと「マテリアルの数が違う」でメモリが壊れて落ちる)
  4. .x を読み、`MV1SaveModelToMV1File(new, "x", MV1_SAVETYPE_NORMAL, old, TRUE)` でアニメは元の mv1 から持ってきて保存する(マテリアルの色は元の値を名前で写す)
- 結果(長さ1/2・幅1/2): 髪 41280 → 11328、プレイヤー全体 95049 → 65097 三角形、ファイル 6.5MB → 4.0MB。骨190・メッシュ23・アニメ95(名前と長さ)は同じ。マテリアルだけ 23 → 6(同じ名前がまとまる。`CharacterLook` は名前で見て、`Player.cpp` は全部に回すだけなので影響なし)。
- GPU(プレイヤーの描画、ステージ1): 約0.094ms → 約0.06ms。ゲームの中で4方向(距離160)と通常のカメラの絵を比べて、見分けられなかった(`kCameraNear` が100なので、これより近くには映らない)。
  ただし .x を通すと頂点の丸めで全身がごくわずかに変わる(髪を変えない場合で変わるピクセル約2%、ほとんどは 1〜2/255)。
- 動いている髪: 全アニメ95本 × 4つの時間 × 3方向(1140枚)を元のモデルと比べた(`tools/HairLod/hairanim`)。頭の骨のズレは0。差が32/255を超えるピクセルは平均約600・最大1849(92万ピクセル中)。差の一番大きいポーズも見比べて、広がった髪の形は同じだった。DxLib の標準の描画での比較で、ゲームの CharacterLook では立っているポーズしか見ていない。
- `data/Player03.mv1` を「長さ1/2・幅1/2」のものに入れ替えた。元のモデルは git の履歴にある。
- 作り方は `tools/HairLod/README.md`(ツールは全部そこに移した)。

### 2026-11-05 ボスとプレイヤーの押し戻し
- `FixNextPosition::FixNextPosCC`: 片方が `Faction::Player`、もう片方が `Faction::Boss` なら、プレイヤーが重なりの全部(1.0)を退き、ボスは動かない。それ以外は今まで通り半分ずつ。
- それまで `Faction::Boss` を使っている判定が1つも無く、ボスも全部 `Enemy` だったので、**ボスの体の判定(`ColRole::None`)だけ `Boss` にした**(`BossEnemyPirateR0` / `R1` / `BossEnemyKingmech`)。やられ判定(`Hit`)・部位・攻撃判定は `Enemy` のまま(攻撃の処理はそちらのタグを見ている)。デバッグ表示の色は敵と同じ灰色。
- 一時コードでプレイヤーの横に Kingmech と PirateR1 を出して確かめた(どちらも プレイヤー1.0 / ボス0.0)。R0 は同じ変更だが動かしていない。壁とボスに挟まれたときはまだ見ていない。

### 2026-11-05 Kingmech のトドメのムービー(全部自動、約8秒)
- **11/24 に作り直した**(ガトリングの補給・投げ・納刀・爆発は無くなった)。今の流れは 11/24 の「Kingmech のトドメを作り直した」を見る。
- HPが0になる全部の経路(`OnDamage`・`OnGatlingExploded`)で `BossEnemyKingmech::StartFinisher` へ。`EnemyDie` には普通は行かない(プレイヤーが同時にやられたときだけ)。Kingmech は HP0 の「空中で1残す」「叩きつけ」の分岐も無くした。
- `Kingmech/State/KingmechFinisher.h/.cpp`: ボスのステートが監督。全部ここの Phase で進める(時間は実フレーム、定数は .cpp 先頭)。
  Stagger(膝をつく・白く飛ばす) → Supply(ガトリングが落ちてくる) → Cut(飛び上がって切り落とす) → Throw(投げる) → Silence(胸に刺さって止まる) → Slash(血殺の一閃) → Sheath(背を向けて納刀) → Split(上半身がずれる) → Explode(誘爆) → Done。
  白の間にボスを闘技場の中央(`m_arenaCenter`)、プレイヤーをその前へ移し、残りのミサイルを消してガトリングをリセットする。ボス→プレイヤーの向きを `m_front` にして、カメラの位置はみんなこれからの相対(`Point(front, side, height)`)。
- `Player/State/Attack/PlayerStateBossFinisher`: 無敵。KingmechFinisher の指示(`Warp` / `MoveTo` / `PlayAnim` / `Finish`)どおりに動く。ボスが消えたら Idle へ。空中でも `Player::ApplyPos` の落下ステートへ行かないようにした。
- `Camera/CameraState/BossFinisherCamera`: `SetShot`(始まりと終わりの位置・注視点・視野角・長さ)で、実フレームで直線に動かす。
- 真っ二つ: `Render/Shader/EnemyCutPS.hlsl`(黒いシルエットで面の裏を捨て、切り口のそばを白くする。**hlsl は BOM なしで保存すること**。BOM があるとコンパイルに失敗して起動時に assert)。`ModelShaderManager::SetCutPlane / ClearCutPlane`、定数バッファ b6。`BossEnemyKingmech::DrawFinisherCut` で下半身と上半身の2回描く(黒モードのときだけ効く)。
- ガトリング: `ThrowAndStick` で爆発せず刺さる。`Phase::Stuck`(モデルの-Xが銃口)。
- `FinisherUI`(黒帯・白いフラッシュ・斬撃の線)、`BattleManager::GetFinisherScreen()`。ムービー中は HUD を消し、Sheath から血殺の文字も消す(シルエットが隠れるため)。
- 終わり: `m_isLifeZero` が立って全滅扱い → 遷移表どおりリザルト。リザルトへ行くならカメラ・黒帯はそのまま暗転、先のフェーズがあれば次のフレームで元に戻す。ムービー中は `SetIsEventPlaying(true)` で入力とポーズを止める。
- 確認: F2 の Enemy Debug の「Finisher」ボタンですぐ流せる。
- 一時コードでボスを自動で出して15Fごとに撮影し、デモ・ステージ1で最後まで流れること、デモで遷移表の流れから暗転まで進むことを確認した。Debug・Release のビルドは通った。**ゲームで実際に倒して見る確認はまだ**(特に血殺の一撃でHP0にしたとき・ガトリングが無いとき)。
- **ステージ1では血殺の赤いフォグが建物にかからない**(前からの `LitModelPS` のフォグの問題。空だけ赤い)。
- 仮のもの: 音なし、納刀は専用モーションが無いので `AttackPose` → `Idle`、爆発は既存のエフェクトの組み合わせ。ミサイル渡りは入れていない。

### 2026-11-05 Update が 1.0 → 2.0 になる瞬間のラグの原因
- ユーザーのプレイのログ(VS から Debug、約230秒)を見た。1フレームが2回分(25ms以上)になったのは9フレームだけ。原因は次の2つで、**mv1 の数ではない**(Draw:Stage/Enemy/Player は平均 0.15/0.09/0.05ms)。
- **原因1: Debug のエフェクト**。`Draw:Effect` が10〜12.7msのフレームで33msになっていた(frame 6514, 6871, 6876, 6877)。`UpdateEffekseer3D` は `Update` の区切りに入っている(`EffectManager::Update`)ので、エフェクトが多いと `Update` も一緒に増える。
  - 一時コードで血しぶきを繰り返し再生して測った(ステージ1)。Draw:Effect の平均/最大(ms)は 8フレームごとの SplashA: Debug 5.1/8.6・Release 0.31/1.1、SplashC: 11.5/17.4・0.66/1.1、SplashWhite: 15.3/22.1・0.85/1.6。BloodWing 1つ: 0.82/1.5・0.09/0.4。
  - **Debug は Release の約10倍遅い**(Effekseer の `_d` のライブラリのため)。Update も Debug は平均1.4〜3.9ms、Release は0.15〜0.42ms。ラグの確認は Release で行う。
  - 1回の粒の数: SplashA/B 251、SplashC 414、SplashWhite 561。8フレームごとに重ねると 855〜2427。
- **原因2(たぶん): ログの書き込み**。frame 1679, 1739, 1799 で、1フレームの処理は普通なのに間隔だけ 37〜159ms になった。全部 `WriteStats`(60フレームごとに FrameStats.txt を開いて閉じる)の直後。frame 1741 の88msも、記録にない74msが `SetRefreshIndex` の書き込みの所。`FrameProfiler` は書くたびに fopen/fclose していた。
  - **直した**: ログはメモリ(`m_logBuffers`)にためて、別のスレッド(`FrameProfiler::LogThread`)が1秒に1回ファイルへ書く。優先度は低め。終了時に `FrameProfiler::Terminate` が残りを書く(`Application::Terminate` の最初)。ログの形は前と同じ。
  - ファイルの書き込みに毎回0.4秒かかるようにしても(一時コード)、Debug のフレームの間隔は最大21.5msで止まらなかった。
  - VS の「デバッグの停止」で強制終了すると、最後の1秒ほどのログは残らない。
  - 直した後の確認の1回目(ビルドの直後)に 557ms の止まりが1回出たが、続けて4回動かしても出なかった(最大33ms)。原因は分かっていない。
- ステージとの当たり判定(`MV1CollCheck_Capsule` の第2引数 -1)は問題ではない。-1 は全フレームの意味で、`MV1SetupCollInfo` の格子(32×8×32)で近くのポリゴンだけ調べる。当たり判定のモデルは ステージ1 3204三角形・列車 756三角形。カプセル1回 約1.3µs。
  - 一時コードで測った(ステージ1、敵が動いていない状態): 42回/フレームで約0.1ms。`Upd:Collision` の Debug 0.59ms のうち2割弱で、残りは全組み合わせの判定(コライダー44個 → 946組 × 3回のループ)。プレイ中の Upd:Collision は平均0.75ms、最大2.8ms(Debug)。

### 2026-11-05 カメラのデバッグ機能を今のコードに合わせた
- **Camera Check**(`CameraManager::DrawDebugWindow`): FOV Offset のスイッチ、ブレンドの進み(`CameraStateBase::IsBlending` を public にし、`GetBlendElapsed / GetBlendLength` を追加)、ロック・攻撃の対象の有無、State の位置と描画の位置(`m_renderPos`)、注視点、角度、補正前後の距離、FOV の内訳(state + offset + punch)、シェイクの残りを出す。`GetCameraTypeName` に抜けていた Type を足した。
- **フォトモード**: 開始位置を `GetPos()` から `m_renderPos`(ステージとの補正込み)にし、開始時の視野角を `m_renderFov` にした(`imguiApp::SetOverrideCameraFov`)。前はボス戦の +20° などが消えて `m_camFovDeg` に飛んでいた。ステージ編集も同じ。
- **Camera Debug**: Angle H の向きをゲームの `m_angleH`(カメラ→注視点)に合わせた(左右が逆だった)。**前の値とは符号が逆になる**。Sync From Current で視野角も写す。
- **Camera Animator**: `CameraKeyframe::fov`(ラジアン)を追加。Save Camera で今の視野角を保存し、Keyframe Editor で編集できる。再生は `UpdateBlend` と同じ計算(`fovEasingMode / fovEasingPower / fovDuration` も編集できる)で、区間の長さは位置と視野角の長いほう。前は再生中ずっと60°だった。
- **Camera Keyframe Editor**: isChase の区間は追いつくまで次へ進まない(`UpdateBlend` / `IsBlending` と同じ。`kChaseArriveDistance` を CameraStateBase.h へ移した)。EaseOutBack / EaseOutExpo のときは Power を編集できない。Slerp に「Pivot = Player」ボタン(ゲームのカメラの Slerp はプレイヤー中心)。最後のキーフレームのブレンド設定は未使用と表示する。
- MSBuild(Debug x64)はゲーム起動中だったので、出力先を scratchpad にしてビルド・リンクまで確認した。**プロジェクトの exe はまだ前のまま・ゲームでの確認もまだ**。

### 2026-11-04 プレイヤーのHUD(HP・スキル・必殺技ゲージ)
- **詳しくは `../進捗/note_プレイヤーのHUD.md`**(図あり)。
- `data/UI/` をフォルダ分けしたので、KessatsuUI の画像を `data/UI/bloodUI/〜` に変えた。
- `UI/PlayerHUD.h/.cpp`(UIBase 継承、Front)。`UIManager::InGameInit(camera, player)` で登録、プレイヤーは weak_ptr。`Player::GetMaxHp()` / `GetMaxGauge()` を追加。
  - HP・スキル: `PlayerHP.png` を外枠に、1×26px の `gauge_hp` / `gauge_Skill` / `gauge_brack` を横に伸ばす。表示用の割合を毎フレーム15%ずつ本当の値へ近づける。
  - 必殺技: 紋章 → 青い縄(全部暗く) → 青い縄(`DrawCircleGaugeF` で割合ぶん、ReverseX で時計回り) → 黒い輪(縄が透明) → 満タンなら紫の輪を加算で点滅。
  - 縮小で透明な白がにじんで灰色になるので、乗算済みアルファで読み(`SetUsePremulAlphaConvertLoad`)、`DX_BLENDMODE_PMA_ALPHA` で描く。紋章の画像は外側に白いぼかしがあるので一番先に描く。
- Debug・Release ともビルドは通った。ステージ1で画面を撮って位置・重なりを確認。**戦ってゲージが動くところの確認はまだ**。

### 2026-11-24 プレイヤーのHUDを作り直した(HP・スキル)
- 上の 11-04 の HP・スキルのバー(PlayerHP.png と 1px のゲージ)は**使わなくなった**。必殺技ゲージ(丸)は前のまま。画像の古いファイルは `data/UI/HUD/` に残っている。
- デザインはモックで決めた(`../tools/HudMock/`。最後の形は `wind_mock.html` の C1 で風は弱い)。
  - HP: 必殺技の輪から弧で出て、右へ直線で伸びる。色は「静脈血と白銀」(暗い赤・銀の縁)。中に銀の象嵌の線、1/4ごとに菱形(HPがそこより減ると暗くなる)。減った分は白っぽい残像が40F待ってから縮む。3割を切ると赤く脈打つ。
  - スキル: HPの直線の下に区切りのない1本のゲージ。1回分(20)以上あれば銀、足りなければ暗い色。1回分たまると光り、使うと減った所が白く弾ける。右端は赤い目釘。
  - HPの右端: 鞘の先の金具(鐺)と巻いた下げ緒。菊結びの房が後ろへなびき、被弾とスキルで振り子のように揺れる。
- 動かない所は画像: `data/UI/HUD/hud_frame.png`(縁・地・鐺・下げ緒・スキルの枠・目釘)/ `hud_fill.png`(HPとスキルの中身)/ `hud_band.png`(帯の白い形。残像・脈・光に使う)/ `hud_tassel.png`(紐・結び・房頭)。
  - 作り直しは `../tools/HudGen/MakeHudParts.ps1`(`hud_parts.html` を Edge のヘッドレスで撮る)。シートは 1024x256 に設計座標の x 0〜640・y -16〜144 を描いている(1.6倍)。**形の数値を変えたら hud_parts.html と PlayerHUD.cpp の定数を両方直す**。
- `PlayerHUD`: HPの中身はシートを弧に沿って切り取って描く(`DrawHpRange`。弧は内と外の半径の帯を細かく区切ったポリゴン、直線は四角。UVはシートの座標)。スキルは平行四辺形で切り取る(`DrawSkillRange`)。房の糸は2次曲線の折れ線を `DrawLineAA` で描き、上の部分は画像を回す。
- 弧のいちばん上は設計座標で y=-7 まで出るので、**HUD全体(必殺技の輪も)を `kOffsetY`(12)下げた**。
- `Player::GetSkillCost()` を追加。
- (追記)HPの赤が暗くて見づらかったので、明るい赤(c2: 暗 #8a1a24 / 中 #dc3a48 / つや #ff9aa4)にした。房・結び目・巻いた下げ緒・目釘の赤も同じ色にそろえた(`hud_parts.html` の `CORD` / `CORD_L`、糸は `PlayerHUD.cpp` の `kThreadColors`)。比べた画像は `../tools/HudMock/red_compare_game.png`。
  - `MakeHudParts.ps1` は `-HpColor "暗,中,明"`(#なし)でHPの色を、`-Parts fill` のように作る画像を選べる。
- (追記)必殺技ゲージのたまる所の案は `../tools/HudMock/ult_mock.html`(9案)・`ultblue_mock.html`(青い縄の明るさ6案)。**B4(1.8倍＋にじむ光)に決めて入れた**:
  - たまった所: 縄の画像を `DrawCircleGaugeF` で描いたあと、同じ画像を加算(`kUltBrightAdd` 204)で重ねて明るくする。
  - にじむ光: 縄をぼかした `hud_ultglow.png`(UltGaugeColor.png と中心が同じで、にじむ分だけ周りが広い。1100x1142)を、黒い輪の下(強め)と上(薄め)に加算。強さはゆっくり呼吸する(`kUltGlow〜`)。
  - たまっている先に光の点 `hud_spark.png`(加算・少し瞬く)。縄の半径は `kUltRopeRadius`(63)。
  - どちらも `MakeHudParts.ps1 -Parts ultglow` / `-Parts spark` で作り直せる(`-Parts` は1つずつ。`-File` で呼ぶと配列にならないため)。
  - **たまる向きを直した**: 11-04 のメモでは「左右反転(ReverseX)で時計回り」とあったが、測ると**反時計回り**だった。ReverseX を FALSE にして上から時計回りにした。
  - Release で一時的に必殺技65にして撮り、時計回りにたまり先の光が端に来ることを確認した(初期値は戻した)。満タンも撮った。
- Debug・Release(x64)ともビルドは通った。Release の `-bench -stage=3` で撮って、満タンのときと、一時的に初期値を変えたとき(HP22・スキル47・必殺技65)の見た目を確認した(初期値は戻した)。**実際に戦って、減る・たまる・房が揺れる動きの確認はまだ**。
- (11/26)象嵌の菱形をコードで描くのをやめて画像にした: `hud_markon.png`(HPがある・銀)/ `hud_markoff.png`(減った・暗い灰)。設計座標の4倍(64x80)で、`kMarkScale` 0.25 で描く。作り直しは `MakeHudParts.ps1 -Parts markon` / `markoff`。
  HPの左端(弧の始まり)が切りっぱなしだったので、`hud_frame.png` の左端に銀の鯉口の金具を付けた(`hud_parts.html` の `koiguchi()`。右端の鐺と対)。最初は縁を四角い端で黒く閉じたが、やめた。Release で撮って確認した。
  - `MakeHudParts.ps1` を PowerShell ツールから `powershell -File` で呼ぶと止まった。Git Bash から msedge を直接呼んで作った(`--user-data-dir` を別にする)。スクリプトにも `--user-data-dir` を足した(止まらなくなったかは未確認)。
- (11/26)**必殺技ゲージの画像が荒かった**: 943px などの大きい画像を GPU で約1/6に縮めて描いていたため(バイリニアは縮める前に平均しないので、縄の模様・「殺」の縁がギザギザになる)。
  画像を前もって描く大きさにきれいに縮め(`tools/HudGen/ShrinkUltParts.ps1`。GDI+ の HighQualityBicubic)、ゲームでは等倍で描く(`kUltRingScale` など全部 1.0)。
  - 元の大きい画像は `tools/HudGen/ult_src/`(UltGaugeBase / UltGauge / UltGaugeColor / UltGauge_circle / hud_ultglow / hud_spark)。`MakeHudParts.ps1` の ultglow / spark は ult_src に書くようにしたので、作り直したら `ShrinkUltParts.ps1` を流す。
  - 画面が 1280x720 固定(`Game::GetScale()` が1)なのが前提。解像度を上げるなら、縮める倍率を2倍にしてスケールを0.5にする(2倍で試したら「殺」の縁がまだ少し荒かった)。
  - Release の `-bench -stage=3` で撮って、輪と「殺」の縁がなめらかになったのを確認した。たまる途中(DrawCircleGauge)の見た目は画面ではまだ見ていない。

### 2026-11-04 NG4風のメニューUI(MenuUI)・ステージセレクトに使用
- **詳しくは `../進捗/note_メニューUI.md`**(図あり)。
- `UI/MenuUI.h/.cpp`(vcxproj/filters に登録)。UIBase は継承していない(シーンが直接持つ)。設計解像度(1280x720)で書いて `Game::ScaleX/Y` で描く。
  - `SetTitle` / `SetListHeader` / `SetItems` / `SetCursor`(変わったら選択帯のアニメをやり直す) / `SetDetail(見出し, 名前, 説明)`。毎フレーム `Update` → `Draw`。
  - 描く順: 背景の色 → 斜めの格子(加算) → 流れるドット(加算、v をずらす) → 周辺減光(乗算) → タイトルの線 → 左のパネル(9スライスの枠・見出しの帯・項目) → 右のパネル → 下のボタン説明。
  - 選択帯: 光(加算・sinで明滅) → ベース(左が濃いグラデを `DrawModiGraphF` で反転して描く。幅を10Fで伸ばす) → 網点を暗く重ねる → 左端の明るい線。出始めの4Fはちらつかせる。
  - 繰り返し貼るのは `DrawTiled`(DrawPolygon2D ＋ `DX_TEXADDRESS_WRAP`)。繰り返す画像は2のべき乗の大きさにすること。
  - 文字は「游明朝」のアンチエイリアスフォントを Init で作る(大きさは GetScale を掛ける)。説明は Shift-JIS の2バイト文字を見て幅で折り返す。
  - 描くときだけ `DX_DRAWMODE_BILINEAR`(拡大した画像が段々にならないように)。
- 画像は `data/UI/Menu/`(白ベース、色は SetDrawBright で付ける)。**仮素材**で、`tools/MenuUIGen/MakeMenuPng.ps1` で作り直せる(BOM付きUTF-8で保存。PowerShell の `[Math]::Max(0, x)` は整数版になるので 0.0 / 1.0 と書く)。
  frame9(枠 48px・角16) / select_base / halftone(8px) / glow(加算用、黒背景) / bracket / line_fade / grid(64px) / rain(256px) / vignette(乗算用)。ボタンは `data/UI/button/A.png`。
- `StageSelectScene`: 前の文字だけの表示をやめて `m_menu` で描く。`ApplyCursor()` で右のパネルにステージ名・説明。
- Debug(x64)でビルドは通った。起動して画面を撮り、表示・カーソル移動・折り返しを確認した。シェーダーはまだ使っていない(背景のぼかし・グリッチなどは後で)。

### 2026-11-06 ステージ1の仕上げ(隙間・色・見えない面・敵の数)
- **詳しくは `../tools/CyberStage/ステージ1_設計.md` の「仕上げ」**。Unity は閉じていたので batchmode で保存済みのシーンに足して消した(`Assets/Editor/CyberStagePolish.cs`。`ApplyAll` は適用済みなので2回呼ばない。前のシーンは `ninja_motion/Backup/CyberStage1Scene_before_1106.unity`)。
- 隙間: 当たり判定から歩ける所を求め、壁の奥に見た目が無い85か所を建物の箱でふさいだ。縦穴の上の足場の外と妖魔の部屋の扉の左右は何も無く落ちたので見えない壁を足した。壁ぎわに車・コンテナなど31個。
- 敵: 3 → 4 → 5 → 6 → 7 → 8 → ボス(`Enemies005.csv`)。足元に床があり物に埋まっていないことは Unity で確認した。
- 色: 区画ごとの色(`CyberStageTool.Zones`)、`convert.exe night`(拡散0.4・環境0.5)で面の向きの陰影を出した。床は濃淡を強めた。
- 見えない面: 通り道から映らない三角形を書き出さない(`CyberStageVisibility`)。見た目 約51万 → 約28万三角形、頂点 約88万 → 約48万、mv1 4.4MB → 2.7MB、メッシュ 768 → 500。遠くの超高層ビルは夜空の絵に置き換えて消した。テクスチャは小物を512に縮め、66MB → 32MB。Release のピークは 1.37GB(`-bench=900 -stage=3`。11/04 の記録はステージ内 1.57GB で、同じ測り方の比較ではない)。
  - **シーンを直したら Tools > Cyber Stage > 3. Bake Hidden Faces And Export**。
  - ランダムな300視点で面を省かない mv1 と比べた: 違うピクセルは全体の0.29%、一番多い視点で1.4%(細い隙間の向こうの建物の一部)。
- ゲーム側:
  - `SkyBox` を使えるようにした(`Init(フォルダ)`、`Draw` で今のカメラを囲む)。`StageInfo::skyDir`、`SceneMain::m_skyBox`。血殺の背景は空の上に塗る。
  - **`LitModelPS` のフォグが効くようにした**(`MV1VertexShader.hlsl` で `g_Common.Fog.Mode == 3` なら計算)。前は `Fog.x` がいつも1で、夜のフォグも血殺の赤いフォグも建物にかかっていなかった。
    **`SetFogEnable(FALSE)` だけでは `Fog.Mode` が3のまま残る**ので、切る前に `SetFogStartEnd` で距離を遠くへ送る(`Stage::Draw`、`BloodKillFog::EndStage`)。新しくフォグを使うときも同じにする。
- 確認: Debug・Release ともビルドは通った。Release で `-bench=900 -stage=3` は最後まで動いた。絵はゲームと同じライト・明かり・フォグの preview(scratchpad)で通り道の54か所を確認した。**実際に遊んでの確認はまだ**(敵8体の谷の戦いやすさ、小物に敵が引っかからないか、血殺の赤いフォグの見え方)。

### 2026-11-06 暗殺対象のUI(AssasinTargetUI)
- `UI/AssasinTargetUI.h/.cpp`(UIBase 継承、Front)。`UIManager::InGameInit` で登録。対象の頭の上に、丸いアイコン・Yボタン・右へ伸びる赤い帯・「暗殺」の文字を出す。値は .cpp 先頭。
- 出す条件(`FindTarget`): `Player::GetAssasinTarget()` がいて、`Player::CanInputAssasinState()`(今回追加。Idle / Move / FastRun / Jump / Fall)が true、血殺・イベント中でない。**暗殺に入れるステートを増やしたら `CanInputAssasinState` も直すこと**。
- 位置は Draw の中で敵の足元(`GetRigidBody().GetPos()`)+ `kEnemyHeight`(200)を `ConvWorldPosToScreenPos`。敵の種類で背の高さが違うと合わないので、そのときは敵ごとに高さを持たせる。カメラの後ろ(z が 0〜1 の外)は描かない。対象が変わったらアニメをやり直す。普通に対象がいなくなったときはすぐ消す。
- 暗殺が始まったとき(`Player::GetIsAssasinating()` が true)は約0.3秒のリアクションをしてから消す。アイコンが大きくなり、白い円を重ねて光らせ、帯が左へ縮み、全体がフェードする。カメラが切り替わるので、リアクション中は画面の位置を止める(`m_drawX/Y`)。値は .cpp 先頭の `kExit〜`。
- 全体の大きさは `kUIScale`(0.8)を変える。画像・帯・文字・`kIconLift` にまとめて効く。
- 素材: `data/UI/Assasin/icon.png`(`tools/AssasinUIGen/MakeAssasinIcon.ps1` で作る。丸の中心は .cpp の `kIconCenterX/Y` と合わせる)、`button/Y.png`、帯は `Menu/select_base.png` を赤くして左右反転。アイコンとボタンは乗算済みアルファ。
- `PartBrokenKillUI`(UIBase 継承、Front、`UIManager::InGameInit` で登録)は確殺対象の体の中心に赤い刃の×とYボタンを出す。全体の大きさは `kUIScale`(0.7)、位置は足元+ `kEnemyCenterHeight`(100)。値は .cpp 先頭。
- 確殺UIを出す条件(`FindTarget`): `Player::GetPartBrokenTarget()` がいて、`Player::CanInputPartBrokenState()`(今回追加。Idle / Move / FastRun / Attack / AttackLanding / SkillAttack)が true、血殺・イベント中でない。**確殺に入れるステートを増やしたら `CanInputPartBrokenState` も直すこと**。攻撃中はキャンセルできるフレーム前でも出る(途中で消えてチラつかないように)。
- Idle / Move / FastRun は暗殺の入力が確殺より先なので、暗殺対象がいるときは確殺UIを出さない。
- 確殺が始まったら(`GetIsPartBrokenKilling()`)約0.3秒のリアクション。刃が白くなり長く細くなって弾け、真ん中の丸は光ってフェードする。画面の位置は止める。値は `kExit〜`。
- 素材: `data/UI/PartBrokenKill/blade.png`(`tools/AssasinUIGen/MakePartBrokenBlade.ps1` で作る白一色の刃。赤は `SetDrawBright` で付ける。1枚で赤い刃・明滅・白い芯・白くなる動きを描く)。
- Debug(x64)でビルドは通った。一時コードでステージ1のプレイヤーの前に未発見の敵を出して、頭の上に出ることと、地上暗殺に入ったときのリアクション、確殺UIの出る動きと確殺に入ったときのリアクションを画面で確認した(一時コードは消した)。**実際に操作しての確認はまだ**(攻撃中の表示、対象の切り替わり、空中暗殺のリアクション、確殺の別パターン、壁の向こうの敵に出ないか)。

### 2026-11-07 UIのUpdateの引数をなくした
- `UIBase::Update(Input& input)` → `Update()`。`UIManager` と各UIも同じ。Input はシングルトンなので、UIで入力が要るときは Player と同じく `Input::GetInstance()` で取る(今は入力を使っているUIはない)。
- `UI/UIBase.h` / `UIBase.cpp` / `FontManager` は Shift-JIS(ほかのUIは UTF-8)。スクリプトで書き換えるときは文字コードに注意。

### 2026-11-07 ガードブレイクのチャンスUI(GuardBreakChanceUI)
- `UI/GuardBreakChanceUI.h/.cpp` を追加(vcxproj/filters、`UIManager::InGameInit` に登録)。チャンス中に敵の体の中心(足元+100)へ出す。
- デザイン: グラデーションの青い×の刃と周りの光、後ろの丸い光、深い青の丸の中に残り時間のリング、つやのある青い丸に白いY、右へ透明になる青い帯に「ガードブレイク」(游明朝、紺のふち)。形は確殺と同じ×なので、見分けるのは色・リング・帯。
- 素材は `data/UI/GuardBreak/`(blade / blade_glow / glow / disc / button / band の6枚)。作り直しは `tools/AssasinUIGen/MakeGuardBreakUI.ps1`。色は画像に入っている(べた塗りに見えないようグラデーションにした)。白く光らせるときだけ確殺の白い `blade.png` を重ねる。
- 敵が白いので、白は文字とYだけにして青を主にしている。リングを丸に乗せる・帯の文字の範囲は透かさない、は白い敵の上で読めるようにするため。
- 残り時間は `PlayerStateGuardBreakChance::GetRemainRate()`。残り3割で刃が明るい青に点滅。リングは画像なしで `DrawLineAA` をつないで描く(`DrawRing`)。
- Yを押した(`Player::IsGuardBreakAttacking()`)ら18Fのリアクション: 白くなり、刃が長く細くなって弾け、波紋が広がり、帯は右へ流れる。それ以外で終わったら20Fで縮みながら消える。消えている間は画面の位置を止める。
- Debug(x64)でビルドは通った。**ゲームでの確認はまだ**(大きさ、文字が帯に収まるか、帯の向き、明るいステージでの見やすさ)。

### 2026-11-07 画面に出してからモニターの更新を待つようにした(描画が遅れて感じる件)
- ログでは描画は軽く(Release・待ちなしのステージ1で1フレーム平均0.35ms)、遅れて感じるのは画面に出すまでの待ちと考えた。
- `Application::Run` の順番を「更新 → 描画 → 待つ → ScreenFlip」から「更新 → 描画 → ScreenFlip → 待つ」に変更。区切りの順番も Flip → Wait になった。
- Release の `-bench=1800 -stage=3` で確認: 間隔 平均16.68ms、更新の取りこぼし0回、フレームの始まりから画面に出すまで 約15ms → 約1ms。20ms超えは2回(次のフレームが短くなる前からあるずれ)。
- **遅れの短縮はコードからの見込みで、モニターに映るまでは測っていない。実際に遊んでの確認はまだ**。変わらなければカメラの追従(`PlayerFollowCamera.cpp` の `kCameraLerpFactor` 0.1)を見る。

### 2026-11-07 ステージ1の道を曲げた(一本道でランゲームのようだった件)
- **詳しくは `../tools/CyberStage/ステージ1_設計.md` の「曲げた道」**。区画の境目7か所で90度に曲げた。区画の表の Z は曲げる前の座標。
- ツールは `ninja_motion/Assets/Editor/CyberStageTurns.cs`。**`Apply` は適用済みなので2回呼ばない**。前のシーンは `ninja_motion/Backup/CyberStage1Scene_before_turns_1107.unity`、見えない面のデータの控えは `VisibilityBake_before_turns_1107.bytes`、`CyberStagePolish.cs` の控えは `CyberStagePolish_before_turns.cs.txt`。
- 書き出した物: `CyberStage.mv1` / `CyberStageCol.mv1` / `Enemies005.csv` / `WallZones/Stage005.csv` / `PhaseAreas/Stage005.csv` / `Lights/Stage005.csv`。ゲームのコードと `PhaseStage005.csv` は変えていない(エリア名が同じ)。
- 見た目 約31万三角形(前は約28万)、当たり判定 4404三角形。
- 確認: Unity で7か所の角の床と中心線の通り抜け、Release の `-bench=480 -stage=3` で読み込みと正常終了。**実際に操作しての確認はまだ**。
- (追記)**隙間埋めの壁の部品の向きを直した**: 11/06 の `FillRun` は部品が90度ずれて壁の箱に埋まり、建物がのっぺり見えていた(部品の表はローカルの+X)。`FillRun` の向きの計算を直し、シーンは `CyberStageTurns.FixGapModules` で `Library/CyberStageAnalyze/runs.txt` の記録を曲げた後の座標に直して、76個を置き直し8個を作った。**適用済みなので2回呼ばない**(印は `CyberStage/99_GapModulesFixed`)。前のシーンは `ninja_motion/Backup/CyberStage1Scene_before_modules_1107.unity`。見た目は約31万三角形のまま。Unity の絵と Release の `-bench=300 -stage=3` で確認した。

### 2026-11-07 BattleSmoothCamera に入るときに壁を見て回るサイドを決める
- `BattleSmoothCamera::Enter` で近いほうのサイドを決めたあと、そのサイドのカメラの目標位置が壁に当たり、逆サイドは当たらないときだけ逆サイドへ(`IsWallHit`)。判定は入るときの1回だけ。両方当たるならそのまま。
- 入ったあとに壁に当たっても反転しない(戦闘中に急に回さないため)。今まで通り `FixStageCollision` で寄るだけ。歩いて PlayerFollowCamera に戻り、また攻撃が当たれば判定し直す。
- `CameraManager::IsStageHit(start, end)`: 線がステージに当たるか。Camera Check の Stage Collision を切ると当たらない扱い。
- 当たり判定用のモデル(colModel)に線を引くので、**見えない壁にも反応する**。線の端が少しかするだけでも当たり扱い。
- 目標位置・注視点の計算を `CalcGoalPos(角度指定)` / `CalcGoalTarget` に切り出した。
- MSBuild(Debug x64)でビルドは通った。**ゲームでの確認はまだ**。

### 2026-11-07 プレイヤーのきりもみの被弾(PlayerHitKirimomiState)の土台
- `Character/Player/State/Defence/PlayerHitKirimomiState.h/.cpp` を追加し、vcxproj/filters と Player.h(include/friend)に登録。**まだどこからも入らない**(`Player::OnDamage` などから遷移させる)。
- `Player01Anim.csv` に key `HitKirimomi` = `Ninja_HitReact_Explosion`(Player03.mv1 の番号42・40F)を追加。Enter でループなしで流すだけ。
- `Player::OnDamage` で `data.isKirimomi` なら遷移(ユーザーが作成)。吹っ飛びと着地もユーザーが書いた。`m_rb.m_vel` は毎フレーム0になるので、速度は重力の累積から毎フレーム作る(`EnemyHitAir` と同じ)。
- 直した3点:
  - **Enter は当たり判定の最中(OnDamage の中)に呼ばれる**ので、そこで `SetIsFloor(false)` しても効かず、次のフレームに `IsLeftFloor` で `PlayerStateFall` に移っていた → 上昇中は Update で `SetIsFloor(false)`。
  - `knockBackPower.x` は向きではなく水平の強さ → `Player::CalcKnockBackDir(other)`(攻撃の持ち主→プレイヤーの水平の向き)に掛ける。ミサイルをきりもみにするなら、持ち主(ボス)ではなく判定の位置を基準にする分岐が要る。
  - 着地したら速度を入れない(XZ が残って滑っていた)。
- 敵と同じく `HitInfo` で受ける。`OnDamage` で `knockBackVel` を作って渡し、ステートは `m_info.knockBackVel + 重力` で飛ぶだけ。敵の吸着(toTarget)は足さない。`duration` は使わない(着地で終わる)。
- 中は Phase で進める: `Fly`(吹っ飛び)→ 着地で `Down`(爆発アニメが38Fまで進むのを待つ)→ `GetUp`(`Get_Up_Combat`)→ Idle/Move。38Fで止めるのは、それより後のアニメが立ち姿に戻るため(`kDownEndFrame`)。
  - 今の値だと着地は約40F、倒れきるのは約76Fでずれる。受け身は未実装(`Down` の間だけ回避で `GetUp` を飛ばす案)。
- `knockBackY` が0以下だと最初から落下中の扱いで、地上ではその場に止まる。
- MSBuild(Debug x64)でビルドは通った。ゲームでの確認はまだ。

### 2026-11-07 プレイヤーに起き上がりのアニメを追加(Get_Up_Combat)
- `data/Player03.mv1` のアニメを 95 → 96 本にした。`Player01Anim.csv` に key `GetUp` = `Get_Up_Combat`(65F)を追加。`PlayerHitKirimomiState` の `GetUp` で使う。
- 仰向けから始まるので、`Ninja_HitReact_Explosion` の倒れた姿勢(32F以降)からつながる。向きも合っている。
- `Ninja_HitReact_Explosion` は38Fまで仰向けで、39.9Fでは立ち姿に戻っている。最後まで流すと一瞬立って見えるかもしれないので、`ChangeAnim` の endFrame を38にするとよい。
- 手順は `../tools/PlayerAnim/README.md`。FBX からはアニメだけを取り、メッシュ(髪の削減・マテリアル)は今の Player03.mv1 のまま保存した。
  - Unity: `TruePlayer.controller` にクリップを追加、`SK_VEX_01` を Tools > Skinned Anim FBX Exporter で書き出し(FPS30、XZ固定 `root,pelvis`、**Y固定はOFF**)。
  - FBX は scratchpad に出したので残っていない(この手順で作り直せる)。
- 確認: 髪込みの三角形 65097・メッシュ23・マテリアル6・テクスチャ6は同じ。既存95本の骨の位置を比べて、94本は差 0.1 未満、`Run_Combat_to_Run` だけ最大 3.02(`Player01Anim.csv` では使っていない)。Debug の `-bench=180 -stage=3` で読み込んで正常終了。ゲームで起き上がりを流す確認はまだ。

### 2026-11-08 プレイヤーの空中の被弾(PlayerHitAirState)
- `Character/Player/State/Defence/PlayerHitAirState.h/.cpp`(vcxproj/filters、Player.h の include/friend に登録)。中身は `PlayerHitKirimomiState` のコピー(Fly → Down → GetUp、アニメも同じ `HitKirimomi` → `GetUp`)。
- 違い: **吹き飛ぶ力はプレイヤー側の定数**(`Player.cpp` 先頭の `kAirHitKnockBackXZ` 3 / `kAirHitKnockBackY` 2。重力の倍率はステートの .cpp 先頭の `kGravityRate` 1。どれも仮)。攻撃データの knockBackPower は使わない。
  キリモミと同じく `HitInfo` で受け取る。`OnDamage` で `CalcKnockBackDir(other) × XZ + (0, Y, 0)` を `knockBackVel` に入れて渡す。
- Enter で `m_targetVec` を吹っ飛ぶ向きの逆(攻撃してきた側)にする(水平だけ。0なら変えない)。`PlayerHitKirimomiState` の Enter にも同じ処理を入れた。
- 入口: `Player::OnDamage` のキリモミの分岐の後で `!WasFloor()` なら遷移(キリモミが優先。スキル・必殺技中はその前で return)。前は空中の被弾も `PlayerStateHit` で、アニメが終わるまで空中で止まっていた。
- 無敵時間はキリモミと同じく入れていない(`PlayerStateHit` は Exit で入れる)。
- MSBuild(Debug x64)でビルドは通った。**ゲームでの確認はまだ**(力の大きさ、着地してから倒れて起き上がるのが重くないか)。

### 2026-11-08 F2「Frame Time」に描画の遅れ(Lag)
- FPS の下に `Lag` のバー(`FrameProfiler::DrawLatencyBar`)。入力(フレームの始まり)から画面に出るまでの**目安**。バーの端 = 3フレーム分、目盛りは1フレームごと。
  - 内訳: `Flip`(フレームの始まり → ScreenFlip が返る) / `VBlank`(→ 次のモニターの更新) / `GPU late`(更新を待った後も GPU が終わっていないフレーム数 × 1回分。あれば数字が赤) / `DWM`(ウィンドウモードは Windows が次の更新で合成するので1回分を足す。測ってはいない)。
  - 下の行に60フレームごとの平均・最大。`Log/FrameStats.txt` にも `LATENCY` で出る。
- GPU の終わりは D3D11 のイベントクエリ(`MarkGpuFrameEnd` を ScreenFlip の直前、`UpdateLatency` を Wait の後で待たずに調べる。4個を使い回す)。
- モニターの更新を待たない待ち方(`-pace=busy` など)は、DWM の最後の更新の時刻(`DwmGetCompositionTimingInfo` の qpcVBlank)から次の更新を数える。
- 測った値(Debug・ステージ1のスタート地点・立っているだけ): 既定(VBlank)で平均約33.6ms(2.0フレーム。Flip 2.7 + VBlank 14 + DWM 16.7)。`-pace=busy` は平均約21〜22ms・最大約36ms(フレームの始まりが更新とずれるので毎回変わる)。
- 画面に実際に映った時刻は測れていない(DxLib からスワップチェーンが取れないため)。DWM の1回分は仮定。

### 2026-11-08 F2「Frame Time」に速さ・タイムスケールの記録・一番遅いフレーム
- 症状(ユーザー): ときどきカクつく、プレイヤーや敵がタイムスケールがかかったように重くなる(カメラではない)。
  このゲームは1フレームに1回ぶん動く作り(経過時間で進めない)なので、**フレームが落ちると画面上はスローに見える**。タイムスケールのせいかフレーム落ちかを見分けるために足した。
- `Speed` の欄(グラフの下):
  - グラフ: 水色 = 画面で見た速さ(タイムスケール × 1回分 ÷ 実際の間隔)、黄色 = タイムスケール(フレームの始まりの値)。白い線が 1.0 と 0.5。3秒分。
    水色だけ下がる → フレーム落ち。黄色も下がる → タイムスケール。`Drop` はフレームの間隔が1回分の1.5倍以上だった回数。
  - タイムスケールの変更の新しい8件(フレーム番号・前 → 後・変えたファイルと行)。全部は `Log/TimeScale.txt`。
    `System::SetTimeScale` / `SetTimeScaleForFrames` に `std::source_location` の引数(省略可)を足し、値が変わったときだけ `FrameProfiler::RecordTimeScale` に記録する。フレーム数で戻るときは `System.cpp` の行が出る。
  - プレイヤーの `ownTimeScale`(ジャスト回避など)は入っていない。
- `Worst frame`: 直近3秒で一番フレームの間隔が長かったフレームの内訳を残す(待ち以外で一番長い区切りを赤)。前の「今のフレームの内訳」は `Last frame`(閉じてある)。
- **見つかった問題**: `SceneMain.cpp` の W キーのデバッグ(押している間、毎フレーム 0.1 ↔ 1.0 を切り替える)。W はキーボードの `LB` でもある。
  押した長さによっては**0.1 のまま止まる**(ベンチで W を0.4秒押したら 0.1 で残った)。押している間もガタガタのスローになる。
- Debug(x64)でビルドは通った。ベンチで W を押して、グラフと変更の記録が出ることを確認した。`Worst frame` の表示は画面ではまだ見ていない。
- (追記)ユーザーのプレイのログ(約11分): 遊んでいる間のフレーム落ちは3回(約21〜24ms、処理は軽く Wait から戻るのが遅れただけ)。Flip は平均0.73ms・3ms超えの区間あり(フレーム落ちの原因ではない)。
  タイムスケールの変更は確殺(`PlayerStatePartBrokenKill.cpp:258/280`、毎フレーム)・空中暗殺(0.7)・ガードブレイクのチャンス(0.2)だけで、戻し忘れは無かった。

### 2026-11-08 F2「Frame Time」だけゲームのウィンドウの外に出す
- `Frame Time` は最初からゲームのウィンドウの右(はみ出すならモニターの中に寄せる)に別ウィンドウで出る(`FrameProfiler::SetupWindowPlacement`)。大きさ 560×900、ほかのウィンドウとのドッキングは外す。
  チェック「Outside game window (may stutter)」を切ると中に戻る(ゲームの画面の左上)。
- ImGui の決まりで外に出す機能(ViewportsEnable)は最初の NewFrame より前に入れる必要がある(後から入れると assert)ので、`imguiApp::Init` で入れるようにした。
- **ほかのウィンドウは中に収める**(`imguiApp::KeepWindowsInsideGame`、NewFrame の直後に毎フレーム)。外に出す機能が入っていると、ゲームのウィンドウからはみ出したウィンドウは ImGui が自動で外に出す(Camera Check / Stage Lights は高さ680で下にはみ出していた)。
  `Frame Time` とドラッグ中のもの以外は、はみ出さない位置・大きさに直す(ドッキングのまとまりはノードごと)。**ほかのウィンドウをドラッグで外に出しても、離すと中に戻る**。
- 外のウィンドウは ScreenFlip の**後**に描く(`imguiApp::RenderPlatformWindows`、区切り `ImGui(out)`)。前に描くとゲームの ScreenFlip が平均0.3 → 3.7ms(最大10.8)に延びた。後にすると Flip 平均0.57ms、`ImGui(out)` 平均2.8ms・最大13.6ms(更新を待つ間の空き時間に入る)。
- Debug のベンチ(ステージ1・30秒)で、外に出してもフレーム落ちは0回、Lag は約33.6msのまま。ゲームが重い場面で `ImGui(out)` の最大13.6msが乗ると1フレームを超えるかもしれない(そのときは外に出すのを切って比べる)。

### 2026-11-08 敵を倒したときに床へ血の跡を残す(BloodDecalManager)
- `Render/BloodDecalManager.h/.cpp`(vcxproj/filters に登録)。`AttackTokenManager` と同じく `BattleManager` が `shared_ptr` で持ち、`System::GetInstance().GetBattleMgr()->GetBloodDecalMgr().lock()` で取る。`Update` は `BattleManager::Update` の中で呼ぶ。`Init` はステージが必要なので、`SceneMain::Init` で `BattleManager` を作った後に呼ぶ。`Terminate` はステージのモデルを消す前(`~SceneMain` の最初のほう)。床に貼った板ポリを最大256枚、`DrawPolygonIndexed3D` 1回で描く。上限を超えたら古いものから上書き。値は .cpp 先頭。
- 出す場所: `EnemyBase::PlayFloorBlood(BloodAmount)`。死んだときには出さない。部位破壊(`EnemyBase::OnDamage` の `OnPartBreak` の後)は `Small`、地上の暗殺(`EnemyAssasined` の頭が取れる所)と空中暗殺(`PlayerStateAirAssasin` の Execute の終わり)は `Large`。確殺(`PlayerStatePartBrokenKill` のShort・Longの、Execute から End に変わる所)も `Large`。`OnHeadBreak` は確殺と共通なので、その中には書かない。`SceneMain` が `Init` / `Terminate` / `Draw` を呼ぶ。
- 1回の中身: 足元に血だまり1枚＋プレイヤーの反対側へ飛沫10枚・細かい粒14個(`Small` は大きさ0.45倍・距離0.6倍で飛沫3枚・粒6個)。飛沫は遠いものほど細長い(`Decal::stretch`)。
- 床の探し方: 当たり判定のモデルで床を見つけ、そのまわり±45で**見た目のモデル**に線を飛ばして高さと法線を取る。ステージ1と列車は見た目の床が当たり判定より高い所があり(敵の周りの最大で約39)、当たり判定の高さに貼ると埋まって見えなかった。`Init` で見た目のモデルに `MV1SetupCollInfo` をする(ステージ1で約11ms)。
- はみ出し: 四隅の下に見た目の床が±15で無ければ0.7倍にして、3回試してだめなら出さない。飛沫は壁の向こうと下の段には出さない。
- 描画: `m_stage->Draw()` の直後(`BloodKillFog` の EndStage の前)なので血殺の赤いフォグがかかる。夜のフォグはかからない。ライティングなし、Z書き込みなし。床とのちらつきを防ぐため、頂点を視線に沿ってカメラへ寄せている(画面の位置は変わらない)。
- 時間: 血だまりは2F後に出て10Fで広がる。飛沫は距離÷75F後に出て3Fで広がる(最大で約7F)。空中のときは床へ落ちる分(高さ÷60F)だけ遅れる。色は鮮やかな赤から150Fで暗い赤へ変わる。出てから1200Fで消える(最後の180Fでフェード)。全部タイムスケールで進む。
- 画像: `data/Decal/BloodDecal.png`(エフェクトの画像とは分けている。512pxのマスが2x2。上=血だまり、下=飛沫で上向きに飛ぶ。白ベースで色はコードで掛ける)。作り直しは `../tools/BloodDecalGen/MakeBloodDecal.ps1`。
- 確認: Debug・Release ともビルドは通った。一時コードで敵を出して `PlayFloorBlood` を呼び、ステージ1とデモで `Large` / `Small` の広がり方を画面で確認した。発生の処理は Debug のステージ1で `Large` 約1.1ms・`Small` 約0.6ms。**実際に暗殺・部位破壊しての確認はまだ**(色・量・残る長さ、カメラが動いたときのちらつき、斜面と床の端、空中での出方)。
- (追記)`BattleManager` の持ち物にしたあとも、一時コードで血を出してステージ1の画面で確認した。Debug・Release のビルドと、Release の全ステージのベンチも通った。

### 2026-11-08 血殺のフォグをやめてステージの色変えにした(StageColorGrade)
- `BloodKillFog` は削除。`Render/StageColorGrade.h/.cpp`(vcxproj/filters に登録)に置き換えた。血殺中(`GetIsUltimating`)に背景を塗り、ステージの色を変える。フェードは前と同じ 入り8F / 戻り15F(実フレーム)。
- 色の決め方: 輝度を取り、`blackLevel`〜`whiteLevel` を 0〜1 に広げて、暗い所の色〜明るい所の色へ割り当てる。値は `StageColorGrade.cpp` 先頭の `kRedPreset` / `kGrayPreset`(背景の色も)。**灰色は `Update(isActive, Type::Gray)` で使えるが、まだどこからも呼んでいない**。
- `LitModelPS.hlsl` の最後(フォグの後)で計算。定数は b7(`ColorGradeBuffer`)、`ModelShaderManager::SetColorGrade / ClearColorGrade`。色変え中は明かりの無いステージも `DrawModel` が `LitModelPS` を通す。`Stage::DrawTunnel` も `DrawModel` にした。
- Begin〜End の間に描いたステージだけ変わる。プレイヤー(`CharacterLook`)・敵・床の血の跡(2Dポリゴン)・エフェクトは変わらない。
- フォグの消去に合わせて、`Stage::Draw` の列車・夜のフォグは血殺中もかかる(色変えで一緒に赤くなる)。
- Debug(x64)でビルドは通った。一時コードで色変えを強制して、デモ・列車・ステージ1の赤と、デモ・ステージ1の灰色を画面で確認した(一時コードは消した)。**実際に血殺を出しての確認はまだ**(フェードの速さ・黒い敵との見え方・色の強さ)。

### 2026-11-08 血殺の文字を敵の後ろに描く
- `SceneMain::NormalDraw` の `m_uiManager->DrawBack()` を、敵を描く前(ステージの直後)へ移した。順番は ステージ → DrawBack → 敵 → プレイヤー → エフェクト → Draw。`UILayer::Back` を使っているのは今は `KessatsuUI` だけなので、レイヤーは増やしていない。白い飛沫など、黒い敵の後ろに出したい2Dは `GetLayer()` で `UILayer::Back` を返す。
- 一時コードで血殺の状態にして列車ステージで撮影し、Back のUIが黒い敵とプレイヤーの後ろに出ることを確認した(一時コードは消した)。Debug(x64)でビルドは通った。
- トドメのムービーの `isHideKessatsu`(Sheath から血殺の文字を消す)は削除した。文字が残っても黒い敵は隠れない。文字はムービーの最後まで出る(ゲームでの確認はまだ)。

### 2026-11-08 血殺の白い爆発(2D画像)
- 血殺が始まった瞬間に、白い爆発の画像を敵の後ろに出す。`KessatsuUI` に追加(`UILayer::Back`)。値は .cpp 先頭の `kBurst〜`。
- 動き(実フレーム): 4Fで広がる → 演出が終わるまで残る(最初の66Fは少しずつ広がる) → 演出が終わったらビネットと一緒に15Fで消える(`GetFadeAlpha`。血殺の文字も同じ)。画像は3枚からランダム。向きは右上(`kBurstAngleUp` 30°±`kBurstAngleRange` 12°)。
- 位置: `BattleManager::SetUltStart(frames, burstPos)`。通常は当たった敵の `other.GetWorldPos()`、トドメのムービーはガトリングの位置。Draw で毎フレーム画面の位置に直すのでカメラについてくる。画面の中ほど(`kBurstMinX`〜)に収め、カメラの後ろのときは前の位置のまま。
- 画像は `data/UI/bloodUI/white_burst_0～2.png`(1024px、全部白でアルファが形)。中心が当たった点で、+X へ飛び散る形(全方向だと花火に見えたので作り直した)。芯の破片・細い棘・かすれた筋・破片・霧状の粒(最大16000個)を描き、外側ほど強くノイズで削っている。粒は1〜2pxあるので、`kBurstScale` を小さくしすぎるとつぶれる。作り直しは `../tools/BloodDecalGen/MakeWhiteBurst.ps1`。3Dの `BloodSplash_B_White` はそのまま。
- Debug(x64)でビルドは通った。一時コードで列車ステージの敵の近くに出して、広がり方・消え方・黒い敵とプレイヤーの後ろに出ることを画面で確認した(一時コードは消した)。**実際に血殺を出しての確認はまだ**(血殺のカメラでの位置・大きさ)。

### 2026-11-08 血殺のカメラが寄らないことがあった件
- 原因: 当たった敵がその一撃で死ぬと `GetAttackTarget()` が `nullptr` になり、`UltCameraState` / `SkillKessatuCamera` が同じフレームで `PlayerFollowCamera` に戻っていた(スロー・色変え・文字は出る)。プレイのログで必殺技22回中8回。
- 直したこと: どちらのカメラも `m_enemyPos` を持つ。Enter で `BattleManager::GetUltBurstPos()`(当たった位置)を入れ、敵がいる間は毎フレーム更新する。見失ったらその演出の間は最後の位置のまま(別の敵に飛ばないように取り直さない)。ブレンドの pivot も `m_enemyPos`。
- 一時コードで敵がいない状態で両方のカメラに入れて、演出の120Fの間カメラが戻らないことをログで確認した(一時コードは消した)。Debug(x64)でビルドは通った。**実際に敵を倒しての確認はまだ**。
- 10/20 のメモの「スロー中は `m_ultCount` がほぼ減らない・約228F」は誤り。`m_ultCount` は `int` なので、0<タイムスケール<=1 なら切り捨てで1フレームに1ずつ減る(必殺技120F、スキル血殺60F)。

### 2026-11-09 血殺の墨のビネット
- 血殺の間、画面のふちをムラのある黒で暗くする。`KessatsuUI` の `DrawVignette`(`UILayer::Back`)。描く順は ビネット → 白い爆発 → 血殺の文字 なので、爆発と文字は暗くならない。Back は敵より先に描くので、敵・プレイヤー・エフェクトも暗くならない(暗くなるのはステージと背景だけ)。
- フェードは色変えと同じ 入り8F / 戻り15F(実フレーム、.cpp 先頭の `kVignetteFade〜`)。乗算ではなく、黒をアルファで重ねている(結果は同じで、フェードしやすい)。
- 画像は `data/UI/bloodUI/ink_vignette.png`(1280x720、全部黒でアルファが濃さ)。作り直しは `../tools/BloodDecalGen/MakeInkVignette.ps1`(`Smooth(0.55f, 0.90f, shaped)` が暗くなる範囲、`0.62f` がムラの強さ)。
- 一時コードで血殺の状態にして、列車ステージとステージ1の画面で確認した(一時コードは消した)。Debug(x64)でビルドは通った。**実際に血殺を出しての確認はまだ**。

### 2026-11-09 血殺の斬撃の線(2D画像)
- `KessatsuUI::DrawSlash`。白い爆発の中心から、爆発と同じ向きに白い線を3本出す(1本目が長くて太い、2・3本目は角度と位置を少しずらす)。値は .cpp 先頭の `kSlash〜`。
- 時間は `m_burstFrame` をそのまま使う(実フレーム): 4Fで伸びる(線ごとに1Fずれる) → 演出が終わるまで残る → 爆発・文字・ビネットと一緒に15Fで消える(`GetFadeAlpha`)。
- 描く順は ビネット → 白い爆発 → 線 → 血殺の文字。`UILayer::Back` なので線は黒い敵とプレイヤーの後ろ(ユーザーが選んだ)。手前に出すなら `UIBase` に手前用の描画を足す。
- 画像は `data/UI/bloodUI/slash_streak.png`(1280x96、全部白でアルファが形)。作り直しは `../tools/BloodDecalGen/MakeSlashStreak.ps1`。
- 一時コードで血殺の状態にして、列車ステージとステージ1の画面で確認した(一時コードは消した)。Debug(x64)でビルドは通った。**実際に血殺を出しての確認はまだ**。

### 2026-11-09 通常ヒットの血を新しくした(BloodHit)
- `data/Effect/Blood/BloodHit.efk`(1/20スケール・+Zへ飛ぶ・20倍で再生は前と同じ)。`AsyncData::BloodHitEffect`。`EnemyBase::PlayBloodSplash` の通常ヒットで再生。`EnemyBase.cpp` 先頭の `kUseBloodHit` を false にすると前の A〜C に戻る。必殺技中の白い血・首の血は変えていない。
- 作業ファイルは `../EffectTools/BloodHit/BloodHit_v1〜v3`(v3 が採用版。大きさ確認用の Dummy ノード入り)。テクスチャの生成は `../EffectTools/BloodHit/gen_blood_textures.ps1 出力先 接尾辞`。v3 で使っているのは `BH_Core_d / Chunk_c / Fine_c / Mist_e / Shred_c / Strand_c`(エディタがパスごとにキャッシュするので、作り直すときは接尾辞を変える)。
- ノード: Mist(霧) / Chunk(厚い塊) / Fine(粒) / Shred(暗い破片) / StrandHead+StrandBody(細い糸) / Core(芯。最後に描く)。
- 調べて分かったこと: `LocationAbsValues` の Drag は PVA の初速には効かない。失速は `LocationValues.Type=Easing`(StartRapidly / EndSlowly)で作り、重力だけ力場で足している。移動方向ビルボードは1フレーム目の向きが合わないので `FadeIn.Frame=1` で隠している。形を削って消す表現(AlphaCutoff FCurve)はゲームでも動いた。
- 確認: Release(x64)のビルドは通った。一時コードでステージ1のプレイヤーの前に再生して、新旧を画面で比べた(一時コードは消した)。8Fごとに繰り返し再生した Draw:Effect(平均/最大ms)は Release で BloodHit 約0.13/0.4、BloodSplash(A) 約0.32/1.0。**実際に敵を斬っての確認はまだ**(連打での見え方、敵に重なったときの見え方、Debug の重さ)。

- (追記)通常ヒットの血を3パターンにした。`BloodHit`(A: 横へ飛んで弧を描く)、`BloodHit_C`(低く左右に広がる扇形・粒と糸が多い)、`BloodHit_D`(低く片側(+X)へ流れる)。`AsyncData::BloodHitEffect / C / D` は連続した値にしてあり、`PlayBloodSplash` が `GetRand` で選ぶ。作業ファイルは `../EffectTools/BloodHit/BloodHit_C_v1`・`BloodHit_D_v1`(テクスチャは A と同じ)。Release で撮影して違いを確認した(`../EffectTools/BloodHit/game_patterns_A_C_D.png`)。Draw:Effect は C を8Fごとに繰り返して 約0.13/0.3ms。D は常に同じ側へ流れる(左右反転はまだ無い)。

### 2026-11-09 確殺・暗殺の血を分けた
- 暗殺 `data/Effect/Blood/BloodAssassin.efk`(3回脈打つ・約1.4秒)、確殺 `BloodKill.efk`(17回の噴射が続く・約2.4秒)。首の位置から斜め上へ噴く。テクスチャは BloodHit と同じ。作業ファイルは `../EffectTools/BloodExec/BloodAssassin_v1`・`BloodKill_v1`(Dummy ノード入り)。
- `AsyncData::BloodAssassinEffect / BloodKillEffect`。`EnemyBase::PlayHeadBreakBlood(AsyncData)` に変えて、地上・空中の暗殺と確殺で出し分ける。
- 敵が倒れても首から噴くように `EnemyBase::UpdateHeadBloodPos()`(`SetPosPlayingEffekseer3DEffect` で再生中の位置を動かす)を3つのステートの Update で呼ぶ。粒は `LocationEffectType=WhenCreating` なので、出た後は空中に残り、発生元だけが首についていく。`Pulse1〜3` は親(None)で、時間差と大きさだけ変えている。
- 落とし穴: **別のフォルダへ「名前を付けて保存」すると、テクスチャの参照は元のフォルダのまま**。そのまま書き出すとゲームで白い四角になる(確殺版で実際に起きた)。別の版を作るときは ColorTexture を指定し直す。
- 確認: Release(x64)のビルドは通った。一時コードでステージ1に敵を出して `PlayerStateAssasin` / `PlayerStatePartBrokenKill` に入れ、演出の中で血の出方と首への追従を画面で確認した(一時コードは消した)。**空中暗殺・確殺のLongの片方・ボスは未確認。負荷も未測定**。

### 2026-11-09 部位破壊の血(BloodPartBreak)
- `data/Effect/Blood/BloodPartBreak.efk`(肩から外へ太く噴いて、そのあと約2秒滴る)。`AsyncData::BloodPartBreakEffect`。作業ファイルは `../EffectTools/BloodExec/BloodPartBreak_v1`(Dummy ノード入り)。滴りは `Drip` ノード。
- `EnemyBase::OnDamage` の `OnPartBreak()` の直後に `PlayPartBreakBlood()`。位置は `m_status.leftArmFrame`(-1 なら出ない)、+Z は体の中心から肩へ向かう向き。追従は `UpdatePartBloodPos()` を Swordman / Gunner / Bazooka の `Update` の `m_leftArmPart->Update()` の後で呼ぶ。首の血と共通の `UpdateBloodPos(handle, frame)` にまとめた。ボス(R0/R1)は `OnDamage` の `OnPartBreak` がコメントアウトされているので出ない。デバッグの Z キーの部位破壊でも出ない。
- 確認: Release(x64)のビルドは通った。一時コードで Swordman を出して部位破壊させ、肩から噴くこと・走っても追従することを画面で確認した(一時コードは消した)。実際の攻撃での部位破壊・Gunner / Bazooka は未確認。
- (追記)滴りを太い水滴(`BH_Fine_a`)にして試したが、見た目が変だったので元の細い水滴(`BH_Fine_c`、数30、重力は力場)に戻した。そのあと落下だけ `PVA.Acceleration`(y=-0.014)に変えた(力場の重力は20倍に比例しないため)。敵が向きを変えたフレームで滴りが下へ伸びるのを確認したが、止まっている間はカメラの向きによって体に隠れて見えない。
- 分かったこと: **`LocalForceField` の重力はゲーム側の `SetScale`(20倍)に比例しないらしい**。力場で重力をかけた血はエディタより落ちない(通常ヒット A/C/D・暗殺・確殺・部位破壊の噴出)。`file_export` の magnification=20・再生スケール1 にすると落下が速くなりすぎたので採用していない。PVA の加速度はスケールに比例する。

### 2026-11-09 血殺・トドメの血(BloodUlt)
- `data/Effect/Blood/BloodUlt.efk`(白のみ・奥へ大きく広がる A1)。`AsyncData::BloodUltEffect`。`PlayBloodSplash` の必殺技中と `KingmechFinisher::PlayWhiteBlood` を `BloodSplash_B_White` から置き換えた。
- 作業ファイルは `../EffectTools/BloodExec/BloodUlt_v1`(A1〜A3 白のみ、B1〜B3 白と墨。1=奥へ、2=斜め上へ、3=低く横へ。Dummy ノード入り)。力場の重力は使わず Easing の移動だけ。白と墨のテクスチャは `gen_blood_textures.ps1 出力先 接尾辞 white|ink`。
- 確認: Release(x64)のビルドは通った。一時コードで `SetUltStart` して血殺の画面で撮影した(一時コードは消した)。Draw:Effect は8Fごとの繰り返しで 約0.4〜0.5/1.0〜1.2ms。**白い血は2Dの白い爆発の上だと埋もれる**(黒い敵の上では見える)。実際の血殺・Kingmech のトドメは未確認。
- 灰色に見えたので真っ白に変更(作業ファイルは `BloodUlt_A1W`)。テクスチャは `gen_blood_textures.ps1 出力先 pw pure`(RGB 全部1、アルファを上げる)の `BH_*_pw`。色の乱数と Track の灰色をやめ、半透明の霧(Mist)は黒い敵の上で灰色になるので外した。白い爆発に重なって埋もれるのはユーザー了承済み。変更後の Draw:Effect は未測定(描画ノードは減った)。
- 元の血を削除: `BloodSplash`, `_B`, `_C`, `_B_White`(.efk/.efkefc)と `Texture/Blood*.png` 13枚、`AsyncData::BloodSplashEffectA/B/C/White` と `kUseBloodHit`。戻すときは git から。

### 2026-11-09 スキル血殺の姿勢(途中・自分で実装する)
- 手順は `../進捗/note_スキル血殺の姿勢と旗の実装手順.md`。一度試して動きを確かめ、コードはすべて消した(ユーザーが自分で書く)。段階1の1から。
- 決定: スキル攻撃を自前フレーム(`m_frame`)で進める、最後の一撃で旗を立ててスキルの終わりに血殺を発動、姿勢は `Dodge_Combat_F` の13F(分身と同じ形だった)。
- 11/10: 段階3まで実装済み(1〜2はユーザー、3は一部Claude)。Debug x64のビルドは通った。**ゲームでの確認はまだ**(手順書の段階1・2・3の「確認」)。次は確認と、必要なら段階4の見た目調整。

### 2026-11-11 ガード中の敵のふちを白く光らせる(リムライト)
- `LitModelPS.hlsl` に `GuardRimBuffer`(b8)。`pow(1 - dot(N,V), 細さ) × 色` をフォグの後・色変えの前に足す。色が0なら何もしない。
- `ModelShaderManager::SetGuardRim(色×強さ, 細さ) / ClearGuardRim()`。ふちの光があるときは明かり・色変えが無くても `LitModelPS` で描く。b8 は lit で描くたびに付ける(ステージなどは0のまま)。
- `EnemyBase::UpdateGuardRim()`(今のステートが `EnemyGuard` か派生(BossGuard)なら 6F で出て、それ以外は 12F で消える。実フレーム)、`BeginGuardRim / EndGuardRim`。
  `EnemyManager` が Update の後と Draw の前後で呼ぶので、各敵のコードは触っていない。武器・取れた部位も一緒に光る。
- 値は `EnemyBase.cpp` 先頭の `kGuardRim〜`(色 0.85,0.92,1.0、強さ1.5、明滅±30%・50F、細さ3.0)。
- 血殺中(黒モード)は黒いシェーダーなので光らない。BossArm は自分がガードのステートにならないので光らない。
- Debug(x64)でビルドは通った。fxc で2通り(BUMPMAP 有り/無し)のコンパイルも通った。**ゲームでの確認はまだ**(強さ・細さ、白い敵の上での見え方)。
- (追記)最初はシェーダーへの追記が入っていなかった(Git Bash の python は Store の空のものでスクリプトが動いていなかった)。直した。
- (追記)体全体の光(b8 の param.y)は外した。そのあと反転ハル(法線の向きにふくらませた裏面を加算で描く)でオーラを作ったが、ユーザーに合わなかったので**消した**(シェーダー・コードとも残していない)。ふちの光は細めにした(強さ1.5・細さ3.0)。
- (追記)**オーラ(GuardGlow)はユーザーの判断で全部消した。ガード中は輪郭のふちの光だけ**。
  - 試したもの: ぼかした光(敵を白いシルエットで別の画面に描き、縮めてぼかして加算) → NG4 の録画(`Videos/画面録画/画面録画 2026-11-11 195947.mp4`、8.5秒・13.4秒あたり)に合わせて、動きの後ろに残る白い残像(前のフレームの残像を少しずつ暗くして重ねる、カメラが動いた分ずらす)。
  - 消したもの: `Render/GuardGlow.h/.cpp`、`Render/Shader/GuardSilhouettePS.hlsl`、`ModelShaderManager` のシルエットのモード、`EnemyBase::BeginGuardGlow / EndGuardGlow`、`EnemyManager` の残像の描画、vcxproj/filters の登録。
  - 分かったこと(また作るとき用):
    - 描画先を変えると DxLib のカメラが戻る。**行列(`SetCameraViewMatrix` など)で戻すと `GetCameraPosition()` が2Dの初期値(640,360,-623)のまま**になり、プレイヤーの見た目(`CharacterLook`、この位置で光を計算する)が青白くなった。位置・注視点・上向き・視野角・ニア/ファーを覚えて `SetCameraNearFar` → `SetupCamera_Perspective` → `SetCameraPositionAndTargetAndUpVec` で戻すと直った。
    - `SetDrawZBuffer(DX_SCREEN_BACK)` は0を返すが効かず、別の画面で画面のZは借りられなかった(壁の向こうの敵の光も透けた)。
    - 重さは全部の敵が光って Release で 1フレーム +0.18ms(GPU 込み)。


### 2026-11-11 ガードブレイクの演出(紫の閃光・ガラス片)
- 参考: ユーザーの NG4 の録画 `Videos/画面録画/画面録画 2026-11-11 201252.mp4`(2.4秒・5.5秒・8.5秒あたり)。流れは 白い殻 → 紫の放射状の閃光 → 殻が虹色のガラスになって割れる → 白と黒の破片が飛び散る(約0.6秒)。最初の「全身が白く飛ぶ」はユーザーの希望で作っていない。
- `EnemyGuardBreak::Enter` → `EnemyBase::StartGuardBreakEffect()`: 閃光とガラス片を胸の高さ(足元+100)に20倍で再生(+Z = プレイヤー→敵)。`SetOwnSpeed(1.0)` でチャンスのスロー(0.2)に関係なくふつうの速さ。ガードの光(`m_guardRimRate`)を0にする。値は `EnemyBase.cpp` 先頭の `kGuardBreak〜`。
- エフェクト(`data/Effect/GuardBreak/`、1/20で作成、`AsyncData::GuardBreakFlashEffect / GuardBreakShardsEffect`、System の LoadCommon で読む):
  - `GuardBreakFlash`: Core(白→紫の光)・Haze / Haze2(大きな紫のもや)・Rays(放射状の筋16本、RotatedBillboard でランダムな向き)・Line(横一文字の線)。(ZTest は最初切っていたが、プレイヤーにもかぶるので Zオフセットに変えた。下の追記)。
  - `GuardBreakShards`: ShardWhite(60個)・ShardDark(18個)。Billboard=Fixed でランダムに回転しながら飛び、重力で落ちる(PVA の加速度)。画像 `Texture/GB_Shard.png` は2x2の4種類(UV アニメのランダムな開始で選ぶ)。作り直しは scratchpad の gen_shards.ps1(残していない。四角形・三角形を白で塗るだけ)。
- (追記)白い殻が赤・緑・青に分かれて虹色に割れる処理(`GuardGlow::EndShatter`)も作ったが、わかりづらかったので**消した**(ユーザーの判断)。ガードブレイクで出るのは紫の閃光とガラス片だけ。ガードのふちの光はガードブレイクの瞬間に止める(`m_guardRimRate = 0`)。
- (追記)**直した2点**:
  - ガードブレイク付近でプレイヤーが青白くなる: 閃光の ZTest を切っていたので、敵の後に描くプレイヤーの上にも大きな紫のもやが重なっていた。ZTest を戻し、**Zオフセット(DepthOffset)で閃光だけカメラ側へ寄せた**(Core / Rays / Line 60、Haze / Haze2 100。単位はゲームの cm)。敵の体には隠れず、手前のプレイヤーには隠れる。
    「Zオフセットの拡大(IsDepthOffsetChangedDependingOnParticleScale)」を入れると、オフセットにパーティクルの大きさ(20倍 × もやの大きさ16〜26)まで掛かり、閃光が敵の体の上にしか出なくなったので切っている。
  - ガードブレイクでもプレイヤーに紫が重ならないことを撮って確認した(Release)。
  - (プレイヤーが青白くなるもう1つの原因は、ガード中の白い残像(GuardGlow)のカメラの戻し方だった。GuardGlow は消した。上のリムライトの追記)
- 一時コードで全部の敵を80Fガード → ガードブレイクにして列車ステージで撮った(Release)。紫の光・飛び散る破片が出る。**実際の操作でのガードブレイク・ガードブレイクのチャンスUIとの重なり・ボスでの見え方はまだ**。
### 2026-11-11 敵・ステージをいつも LitModelPS で描く(列車とステージ1で敵の見た目が違った件)
- 原因: `ModelShaderManager::DrawModel` は明かり・色変えが無いと `MV1DrawModel`(DxLib の標準)で描いていた。列車ステージは明かりが無いので標準、ステージ1は `LitModelPS`。
  標準の描画は陰影が薄く白飛びして見え、`LitModelPS` は陰影・反射が出る(同じ場所で撮って比べた)。列車でガードすると `LitModelPS` に切り替わり、ステージ1と同じ見た目になっていた。
- `DrawModel` は黒モード以外いつも `LitModelPS`(シェーダーが読めなかったときだけ標準)。列車・デモ・テストのステージと敵も変わる。
- ステージ1は今まで通り明かり・夜のフォグがかかるので、明るさの違いはそのぶん残る(描き方は同じ)。
- 一時コードで列車の敵を撮り、変更後の普通の描画が前の `LitModelPS` と同じになること、ふちの光が出ることを確認した(白い敵の上だと控えめ。暗い背景だとふちが見える)。4ステージとも `-bench=120` で正常終了。
- **Git Bash の `python` は使えない**(Store の空のもの)。画像の処理は PowerShell の System.Drawing で行った。

### 2026-11-11 画面に付く血(ScreenBloodUI)
- 参考: NG4 の録画 `Videos/画面録画/画面録画 2026-11-11 210744.mp4`。斬った瞬間にレンズへ血が付き、ふちが暗く沈んで、約1.5秒で消える。案A(2D画像だけ)で作った。放射ブラー・色ずれ(案B)は作っていない。
- `UI/ScreenBloodUI.h/.cpp`(UIBase 継承、Front)。`UIManager::InGameInit` で **PlayerHUD より前**に登録しているので、HUD は血の手前に出る。vcxproj/filters に登録した。
- **出すのは暗殺・確殺だけ**(ユーザーの指定。部位破壊・血殺では出さない)。`BattleManager::RequestScreenBlood()` / `TakeScreenBloodRequest()`。床の血(`PlayFloorBlood`)の直後の4か所で呼ぶ: `EnemyAssasined`(地上の暗殺)、`PlayerStateAirAssasin`(空中の暗殺)、`PlayerStatePartBrokenKill`(確殺のShort・Long)。
- **見た目は血殺の血のUI(splash2_UI・white_burst)と同じ、べた塗りでふちがくっきりした墨の飛沫**(最初の陰影つきの丸い血は「変」と言われて作り直した)。
  - 大きな飛沫: 冠のような塊から棘と尾を引く粒が飛ぶ。左右の角に1つずつ(上下はランダム、対角が多め)、塊を角に置いて画面の中心へ飛ばす。
  - 粒の帯(splash2_UI のような形): 上か下のふちに1本、ふちに沿って少し内側へ。
  - 根元を中心に3Fで広がり、100Fで消える(最後の45Fでフェード)。色は (128,2,12) のべた塗り。
  - ふちに血殺の墨のビネット(`bloodUI/ink_vignette.png`)を薄く(最大110、90F)。
  - 値は .cpp 先頭。
- 画像: `data/UI/ScreenBlood/`(splat_0〜3・spray_0〜2、1024px。白で形はアルファだけ、乗算済みアルファで読む)。作り直しは `../tools/BloodDecalGen/MakeScreenBlood.ps1`。画像の根元の位置(splat は中心から -0.45×0.49、spray は -0.82×0.49)を変えたら .cpp の `kSplatRootRate` / `kSprayRootRate` も直す。
- 確認: Release・Debug(x64)のビルドは通った。一時コードでステージ1に2回出して画面を撮った(一時コードは消した)。**実際に暗殺・確殺しての確認はまだ**(演出のカメラ・スローと重なったときの見え方、量)。

### 2026-11-20 リザルトの項目アイコンを画像にした(技・殺・時・道・死)
- `ResultUI::DrawIcon(cx, cy, handle, start)`: 円と文字をコードで描くのをやめ、`data/UI/Result/icon_tech/kill/time/item/death.png` を `kIconSize`(80、設計解像度)で描く。出るときの拡大(PopScale)とフェードは前と同じ。`m_iconFont` は消した。
- 画像は Illustrator で作る(`../tools/ResultIconGen/MakeResultIcon.ps1`)。KSO黒龍爽の字＋赤い筆の円相、下から墨が垂れる(型 F)。
- 真ん中の項目と計算式の字を「切」→「殺」にした。見出しは【切る数】→【キル数】。
- Debug(x64)でビルドは通った。`-result` で起動して画面を撮り、5つとも出るのを確認した。

### 2026-11-20 タイトルの背景にステージ1の夜の街(TitleCity)
- イメージ画像 `../進捗/タイトル背景案_夜の街.png`(プレイヤー・ロゴはゲームの画、背景は手描き)で決めた「屋上から夜の街を見下ろす・ぼかす」をステージ1で作った。
- **`Stage/TitleCity`**: `Stage` クラスは使わない(当たり判定の登録・ステージ1の敵の読み込みまで走るため)。`CyberStage.mv1` を直接読み、床の高さは当たり判定のモデルで `Stage::GameInit` と同じく合わせる。空 `SkyBox`(CyberStage/Sky)、明かり `StageLights`(5番)、夜のもや。
  - 描き方: 画面の 1/2 の `MakeScreen` に背景用のカメラ(ステージの座標 (-6000,2500,22000) から (3000,0,29000) を見る、画角45°)で描く → 明るい所を `DX_GRAPH_FILTER_BRIGHT_CLIP` で 1/4 の画面に取り出してぼかす(にじみ) → 全体を `GAUSS` でぼかす → 画面いっぱいに貼り、にじみを加算。カメラ・ライトは描く前に覚えて戻す(`SetDrawScreen` でカメラが戻るため)。
  - **ステージの明かりは周りを照らすだけで、遠くからは光って見えない**(明かりは通りの低い所にあってビルに隠れる)。なので光の玉を足した: 明かりの CSV の位置に玉 + **ビルの壁(横向きの面・高さ150以上)に面積に比例してランダムに 2500 個の窓の明かり**(暖色が多め・時々赤・青白、大きさ 220〜560)。深さは見るが書かない加算のビルボード、ゆっくり瞬く。
  - もやは本編より暗く (22,12,32)。明かりは描いた後に空のリストを渡して、タイトルのキャラに残さない。
- `TitleBackUI` は塗りつぶしをやめて周辺減光だけ(街の後に掛ける)。シーンの描画順: 街 → 周辺減光 → プレイヤー → UI。
- 確認: Debug x64 でビルドして撮影。ぼけた夜の街に窓の光の玉が並ぶ。画面の左端(y=350 付近)に細い黒い線が少し見える(背景用カメラの近くの何か)。背景は揺れ(カメラシェイク)では動かない。読み込みの時間は測っていない。

### 2026-11-26 タイトルに右から左へ流れる火の粉(TitleEmberUI)
- `UI/Title/TitleEmberUI.h/.cpp`(vcxproj/filters に登録)。2D で70個、加算で 外の光(円を4枚重ねて外ほど薄く)→ 尾(2段で先ほど細く薄く)→ 芯。値は .cpp 先頭。
- 奥ほど小さく遅い(`depth` の2乗で奥を多め)、上下にゆらぎ・ちらつき、寿命の出始め・終わりでフェード。画面の外に出たら右端から出し直す。
- シーンで `TitleInit` の直後に Add(ロゴ・白い光・PRESS より奥、プレイヤーより手前)。斬った瞬間(`kImpactFrame`)に `Gust()` で一瞬速くなる。
- Debug x64 でビルドして撮影で確認。斬った瞬間の突風は画面では見ていない。

### 2026-11-20 タイトルのプレイヤーを IdaFaber の Mv1LikeUnity(Unity と同じ描き方)で描く
- 髪がまばら(地肌が見える)だった。調べたこと: 風を切っても同じ → 描き方の問題。髪の板の裏面が消えていた(裏面も描くとかなり直った)。CSV の髪の切り抜きを 0.31→0.08 に下げると半透明が白く浮いて悪化。髪を減らす前のモデル(`data/Player03_TitleHair.mv1`、git の 7312d9d の版)も試した。
- ユーザーから `Downloads/LooksLikeUnity_IdaFaber_Dxlib`(IdaFaber の SK_VEX を Unity HDRP と同じ見た目で描くヘッダ `Mv1LikeUnity.h` と専用シェーダー)を渡されたので、**タイトルのプレイヤーはそれで描く**。
  - `Render/Mv1LikeUnity.h`(そのまま写した。関数は全部 inline)。シェーダーの場所は `Application::Init` で `Mv1LikeUnity::ShaderDir()` に入れてから `InitLoadShaders()`(起動時に1回)。
  - データ `data/Title/IdaFaber/`: `SK_VEX_01/`(mv1・`_Materials.txt`・画像。**4096 の画像は 2048 に縮めた**、全部で約 66MB)、`shaders/bin/`、`Ninja_Idle_LookingAround.mv1`(ポーズ)。元は Runtime/ の下。
  - `TitlePlayer`: `MV1LoadModel(SK_VEX_01)` → `LoadMaterials` → `Mv1LikeUnity::Draw`(髪の両面・切り抜きも中でする)。消すときは `ReleaseMaterials` → `MV1DeleteModel`。
  - モーションは別ファイルで骨の数も違う(166本)ので、**`Animation::SetAnimSourceModel(handle, true)` で骨の名前で当てる**(引数を足した。既定は今までどおり番号で当てる。ボスの腕はそのまま)。
  - 光は DxLib の標準ライトを使うので、描く間だけ `SetLightDirection`/`SetLightDifColor` と `Env().sky`(0.12)を変えて戻す。斬った瞬間はライトの色を赤くして 25% 残す(前のふちの光の代わり)。
  - 骨の名前(髪・布・背骨・肩)は Player03 と同じなので、風・息の処理はそのまま。
- **その後「頭はいいが体は前のがいい」となり、2つのモデルを重ねる形にした**:
  - 体 = ゲームのモデル(`PlayerModel` の複製)を CharacterLook で描く。髪のメッシュ(`MAT_HAIR`)は `MV1SetMeshVisible` で隠す。
  - 髪 = SK_VEX_01 の髪のメッシュだけ見せて `Mv1LikeUnity::Draw`。大きさは「`spine_05`→`head` の長さ」で体のモデルにそろえ、どちらも頭の骨を同じ所に置く。
  - 2つは同じポーズ(どちらも `TitlePose` の 116.8077F)・同じ息・同じ風(`PoseModel` ごとに骨の番号を持ち、同じ m_frame の式で動かす)。
  - `CharacterLook::Draw` に「`MV1GetMeshVisible` が FALSE のメッシュは描かない」を足した(本編の見え方は変わらないはず)。Mv1LikeUnity の Draw も隠したメッシュを描かないのを画面で確認。
  - 体の光は前の CharacterLook の設定(ふちの光)、髪の光は DxLib の標準ライト。斬った瞬間はどちらも赤くして 30% 残す。
- 確認: Debug x64 でビルドして撮影。髪が頭にずれずに乗り、地肌のまだらは無く、体は前の見た目。`data/Player03_TitleHair.mv1` は使わなくなったので消した(git の 7312d9d にある)。
- (11/21)**別のPCで髪が白くなった**: `.gitignore` の `[Bb]in/` で `data/Title/IdaFaber/shaders/bin/` が git に入っておらず、シェーダーが無いと Mv1LikeUnity は DxLib の標準描画に戻る(髪が白い)。テクスチャのパスは mv1 の中で既にファイル名だけ(相対)だった。zip の `Runtime/shaders/bin` を戻し、`.gitignore` に `!data/Title/IdaFaber/shaders/bin/` を足した。

### 2026-11-20 タイトルのプレイヤーを後ろ姿＋強い風に変えた(下の顔のアップの欄の置き換え)
- **ポーズ**: アニメCSVに `TitlePose,Ninja_Idle_LookingAround` を足し、`m_anim.Init(…, "TitlePose", false, 再生速度0, -1, 116.8077)` で止める(Update でアニメは進めない)。
- **後ろ向き**: Y に 160°(少しロゴの方)、大きさ 15 倍、頭の骨を (380, -60, 150)。顔が見えないので目線・首をカメラへ回すのはやめた。息(背骨・肩)は残した。
- **風** `UpdateWind`: 髪(前 6段×2・後ろ 7段×3・ポニーテール3)と布(`cng_cloth_01〜04`・`cng_cloth_back_01〜04`、強さ 0.6)を、親から順に「今の骨の向き(子へ)を風の向きへ 38% 寄せる」→ 先ほど風にそろう。その上にばたつき(2つの sin、先ほど大きく根元から遅れる)と突風の強弱。風は画面の右から左・少し上・少し手前 (-1, 0.35, -0.35)。斬った瞬間 `OnImpact` で突風を足して減衰。
  - 回す向きは、回した後に風に近づく方を選んでいる(DxLib の回転の向きに頼らない)。
- 確認: Debug x64 でビルドして撮影。後ろ姿で髪が左へ横に流れ、0.1秒違いで毛先が動く。PRESS の右端が肩と重なって少し見にくい。

### 2026-11-20 タイトルに顔のアップ(TitlePlayer)・髪の揺れ・目線・息
- ※ 上の欄で後ろ姿に変えた(目線・首を回す処理は消した)。
- **`Character/Player/TitlePlayer`**: `PlayerModel` を複製し、Player と同じく `Animation m_anim` ＋ `m_animNames`(アニメCSV)で `GetAnimName("Idle")` をループ。アニメCSVはタイトルでも使うので、起動時に `DataManager::LoadPlayerAnimData()`(public にした)で読む。大きさ 18 倍・頭の骨を (330, -40, 150)・Y に 35° 回して画面右に斜めの顔(ロゴの方を向く)。`CharacterLook` で描く。シーンの `NormalDraw` で `DrawBack` と `Draw` の間。
- **骨はコードで動かす**(モデルにまぶたの骨・シェイプは無いのでまばたきは無し。目玉 `cng_eye_l/r`・あご `cng_jaw`・髪 33本＋ポニーテール3本はある)。
  - 毎フレーム `MV1ResetFrameUserLocalMatrix` でアニメの姿勢に戻し、`RotateFrame`(骨の位置を中心にワールドの回転を足す)を親から順に掛ける。
  - 息: `spine_03`/`spine_05` を 270F 周期で前後、吸うと `clavicle` が上がる、`neck_01` は打ち消し＋ゆっくりさまよう。
  - 髪: 房ごとにずらした sin(根元から先へ遅れる)。斬った瞬間 `OnImpact` で 7° あおって減衰。
  - 目: 置いた時の顔の前を目の骨のローカルの前として覚え、`MGetRotVec2` で見る点へ回す(最大 22°)。斬る前はロゴ、斬った後はカメラ。80〜200F ごとに少しずらす。斬った後は首も 12° カメラへ回す。
  - ふちの光: タイトルの間だけ `CharacterLook::Settings()` を差し替えて描き、戻す。ふだんは青く弱く、斬った瞬間に赤く光って 35% 残る。
- **タイトルカメラの画角を 22° に**(顔がゆがまないように望遠)。1単位=1ピクセルは z=0 の面のままなのでロゴは変わらない。ニア/ファーはシーンで 100/8000。ロゴは x=-110、PRESS は 530 へ左に寄せた。
- 確認: Debug x64 でビルドして撮影(`PrintWindow` で前に出さずに撮る)。斬る前はロゴを見て、斬った後は首と目がカメラへ向く・髪が動くのを確認。**近くで見ると髪の板(髪を減らしたモデル)のギザギザが少し見える**。A で飛ばす・ステージセレクトへ進むはまだ試していない。

### 2026-11-20 タイトルシーンの組み直し(タイトルカメラ・UIManager::TitleInit)
- **TitleScene はカメラと UI を持って、決まったフレームで合図を出すだけ**。85F `TitleLogoUI::Slash()` / 89F `CameraManager::StartCameraShake(9, 20)`(既存の揺れ)と `TitleFlashUI::Start()` / 140F `TitlePressUI::Show()`。途中の A は `SkipDirection`(カメラの寄り・ロゴの出・斬り終わりまで飛ばす)。フェードはシーンのまま。
- **`Camera/CameraState/TitleCamera`**(Type 26・`CameraStateName::TitleCamera`)。z=0 の面で 1単位=設計解像度の1ピクセルになる距離から写す。出始めは 1.06 倍寄った所から 45F で引く(前はロゴの拡大でやっていた)。**注視点はずっと奥(z=100000)**: 既存のシェイクは位置だけ動かすので、注視点が近いとロゴが画面の真ん中に残って揺れない。
  - シーンで `CameraManager` を作って `InitState(TitleCamera)`(プレイヤー・ステージ無し)。`ApplyCameraSettings` は BattleManager が無いと assert するので呼んでいない(Update で設定したカメラのまま描く)。
- **UI は `UIManager::TitleInit` で登録**: `TitleBackUI`(Back レイヤー。暗い色と周辺減光) / `TitleLogoUI`(忍・斬り口の光・閃光の Effekseer 2D。シェーダーの処理は前のまま) / `TitleFlashUI` / `TitlePressUI`。シーンは `UIManager::Get<T>()`(登録した UI を型で取り出す、新しく足した)で持つ。
  - ロゴは 3D の (0, 40, 0) を `ConvWorldPosToScreenPos` で画面に写し、1単位の画面の長さで大きさを決める → カメラの揺れ・寄り引きがそのままロゴに効く。斬ってからの時間はロゴが自分で数える。
  - `NormalDraw` は `DrawBack` → (3D の背景・キャラはここに入れる) → `Draw`。
- Debug x64 でビルドが通り、起動して撮影: 出る・斬る・染まる・垂れる・PRESS が前と同じ位置に出る。斬った直後の連写でロゴが ±3px ほど揺れて止まるのを確認。**A で飛ばす・ステージセレクトへ進むはまだ試していない**。

### 2026-11-20 プレイヤーの登場演出(ステージ1のみ、約5.4秒・全部自動)
- (追記)**C7(StandCamera)は消した**(ユーザーの指示)。C6 → C8 で、C8 は C6 の位置からそのまま右回りで背中へ回り込む。Type 29 は欠番。下の記述の C7 は無い。
- 流れ: スタートの後ろのビルの縁(高さ1816)に立つ → 踏み切って着地点の真上へ → **空中強攻撃**(ComboChain の13番のアニメ・速さ・止めるフレーム)で真下へ突き下ろす → 着地(シェイク・FOVパンチ) → `HeavyAttackLanding` を0.4倍でしゃがみを長く → Idle → 操作へ。
- 着地点・正面は `SceneMain::StartPlayerStartMovie` でプレイヤーの今の位置・向き(`m_stageType == Cyber` のときだけ。カメラの Init の後)。屋上の位置は `PlayerStartMovieFrame::kRoofSide/Height/Front`(着地点からの 横・高さ・前。ビルの高さはDxLibで線を引いて調べた)。
- **カメラ** `Camera/CameraState/PlayerStartMovieCamera/`(Type 27〜30):
  - `PlayerStartMovieCutCamera`: C1〜C5(カットで切り替える部分)を1つで持つ。カットの表は `BuildCuts`。位置は着地点からの(横・高さ・前)、C4 は位置・注視点ともプレイヤーから、C5 は注視点だけプレイヤー。
  - ブレンドする部分はそれぞれ別のステートで、ブレンドの設定を自分で持つ: `LandCamera`(C6、着地点のまわりを回る。C5からはカット) → `TurnCamera`(C8、プレイヤー中心の Slerp・右回りで背中へ。PlayerFollowCamera の初期位置に合わせて切り替える)。
  - 長さ・着地のフレームは `PlayerStartMovieFrame.h` の定数(カメラとプレイヤーで共通)。C1〜C6 はステージとの当たり判定をしない(`IsStageCollisionCamera`)。
- **プレイヤー** `PlayerStateStartMovie`(前からあったファイルを作り替えた。落下のループは使わなくなった): Phase = Roof / Leap / Plunge / Land / Stand。無敵、`SetIsEventPlaying(true)` で入力・HUD を止める(`PlayerHUD` にイベント中は出さない条件を足した)。
  - 屋上は当たり判定のモデルに無く、通りの見えない壁(高さ3000)も通るので、**着地までプレイヤーのコライダーを `SetIsActive(false)`** にして、位置とモデルはステートで直接動かす(`UpdateAngleAndPos`)。`Player::StartStartMovie(frame)` で入る。
- 確認: Debug(x64)でビルドは通った。`-bench -stage=3` でカメラが 0→229→279→325F で切り替わって(C7を消した後)通常のカメラに戻ること、一時コードで各カットの画面を撮って流れを確認した(一時コードは消した)。**カット割りの見え方は仮**(C1 でプレイヤーが小さい等)。ImGui での調整はユーザーがする。
- 未: 土煙のエフェクト、専用の着地アニメ(ヒーロー着地)、スキップ。

### 2026-11-12 タイトル画面(TitleScene)と、ロゴを斬って垂らす演出(シェーダー)
- ※ 11/20 に組み直した(上の欄)。演出の流れ・シェーダーはそのまま、置き場所が `UI/Title〜UI` と `TitleCamera` に移った。
- `Scene/TitleScene.h/.cpp`(vcxproj/filters に登録)。**起動して最初のシーン**(`Application::Run` の `ResetScene<TitleScene>`。前は StageSelectScene)。Pause / Result から戻る先はステージセレクトのまま。
- 流れ(フレームはシーンの始まりから。値は .cpp 先頭): フェードイン30F → 鋼の「忍」と後ろの帯が 1.06 倍から 45F で縮みながら出る → 85F 斬り口の光が左から5Fで走る → 89F 白い閃光(加算10F)・揺れ(20F)・上半分が線に沿って18pxずれてすき間7px → 95F から45Fで斬り口から下へ赤く染まる → 107F から300Fかけて垂れが伸びる → 140F から「PRESS  A  BUTTON」(游明朝)が明滅。
  - 演出の途中で A を押すと 140F まで飛ばす。その後の A でフェードアウトしてステージセレクト。
- **シェーダー `Render/Shader/TitleLogoPS.hlsl`**(実行時にコンパイル。`ModelShaderManager::LoadShaderWithMacro` を public にして使っている)。`DrawPrimitive2DToShader` で四角を1枚描く。定数は b9。
  - t0 = 斬る前の鋼、t1 = 同じ形の赤。画像のピクセル座標で、斬り線より上は線に沿ってずらす、すき間は透明、下は斬り口からの距離で鋼→赤。
  - 垂れ: 20px ごとに1本(6割の列)、太さ・長さ・伸びる速さを乱数で変える。下の透明な所から上へ長さぶん探して、赤の濃い所(α>0.7)があれば血の色(先ほど暗い・真ん中に細い光)。四角は画像より 200px 下に伸ばして、垂れがはみ出せるようにしている。
  - **2D 用の入力は先頭に `SV_POSITION` が要る**(抜くと全部1つずれて、テクスチャ座標が 0 になり何も出なかった)。**hlsl は BOM なしの UTF-8**(BOM があると「Illegal character」でコンパイルに失敗する)。
- 画像は `data/UI/Title/`: `logo_back.png`(帯・交差の筆・しずく・SHINOBI) / `logo_steel.png` / `logo_red.png` / `logo_cut.png`(斬り口の光、加算) と斬り線の `logo_cut.csv`(x,y,向き。画像のピクセル座標)。全部 747x640 で同じ位置。`logo.png` は完成形の1枚(今は使っていない)。
  - Illustrator の `Shinobu_vertical` に `layers: true` を付けると、`exportLayers` がこれらを書き出す(steel / red は完成形の書き出しのときは隠しておく。斬り線は見えない目印の線 `cutMarker` を置いて、縮小・移動の後の位置を読む)。
- 背景は暗い色＋メニューの周辺減光(`data/UI/Menu/vignette.png` を乗算)。
- **斬り線は後ろの暗い赤の斜めの筆と同じ線**(約29°。Illustrator で筆をまっすぐな1本にして、その線で斬る。前は 8° で筆とずれていた)。
- **斬った瞬間の閃光(Effekseer、2D)**: `data/Effect/Title/TitleSlash.efk`。85F(斬り口の光が走り始める)に `PlaySlashEffect` で、斬り線の中心・角度に合わせ、刃の長さをロゴ画像で 510px(斬り線は約445px)にして出す。
  - **エフェクトのスプライトは Billboard=Fixed にすること**。Billboard(カメラを向く)のままだと `SetRotationPlayingEffekseer2DEffect` の回転が効かず、閃光がいつも水平に出ていた(8° のときも実はずれていた)。元データは `TitleSlash_v2/`(v1 は Billboard のまま)。
  - 29° で、閃光・斬り口の光・ずれ・赤く染まる境目が背景の筆とそろうのを連写で確認。**垂れ切った後の画面はまだ見ていない**(撮影が別のウィンドウに隠れたため)。`Effekseer_Set2DSetting` はコンストラクタ、`UpdateEffekseer2D` は Update、`DrawEffekseer2D` はロゴの後・画面の白い光の前。
  - 作り方・数値は `../tools/TitleSlashFx/RESEARCH_NOTES.md`(元の .efkefc は `TitleSlash_v1/`、テクスチャは `gen_slash_tex.ps1`)。画面の白い光と斬り口の光の画像は残して重ねている。
- Debug(x64)でビルドは通った。起動して時間をずらして画面を撮り、斬る・染まる・垂れるまで動くのを確認。閃光が斬り線に沿って走るのも連写で確認した。**A でステージセレクトへ進むところ・A で飛ばすところはまだ試していない**。Release はまだビルドしていない。

### 2026-11-12 タイトルロゴ(Illustrator で作る) → 決定: 10 の「忍」(Shinobu_vertical)
- **決定版 `Shinobu_vertical`**: 「忍 = 刃＋心」で、上の刃を鋼・下の心を血の赤にして境目を斬る(`slash` に中心 `at` を渡す。高さは `SPLIT`)。KSO黒龍爽の忍に面取り・黒いふち・赤い光・落ち影。後ろに赤い筆の帯(先に墨のしずく)と交差する暗い赤の筆、帯の上に縦の SHINOBI(Copperplate)。
  - ゲーム用: **`data/UI/Title/logo.png`(747x640、透過。余白は `GAME_MARGIN`)**。確認用は `../tools/TitleLogoGen/out/Shinobu_vertical_preview.png`。
  - `ONLY = ["Shinobu_vertical"]` で決定版だけ作る(空にすると全部の案)。KSO黒龍爽が入っていない PC では作り直せない。
- 候補だった 05 の斬った文字(`slicedTitle`。`Title_NINJA` 10° / `Title_SHINOBI` 6°)も、他の案と同じくコードと `out/` の出力を残してある(ゲーム用の画像は消した)。`out/R3_〜`・`out/round2/` も参考に残してある。
- タイトル画面(`Scene/TitleScene`)で表示している(下の 11/12 の欄)。
- `../tools/TitleLogoGen/MakeTitleLogo.ps1` が Illustrator を COM(`Illustrator.Application`)で起動し、`title_logo.jsx`(ExtendScript)を実行する。
- 最初の案(フォントの「忍」＋飾り)は「AI臭い」でボツ。**文字はフォントを使わず、筆の線を1画ずつ組む**方式にした(`GLYPHS`: 高さ100の座標で、点の列・太さ・入り(b/s)・抜き(s/f/b))。
  - 線の中心を Catmull-Rom でならし、太さの変化(入り・抜き)とふちの荒れを付けて輪郭にする。抜きが "f" の画は、中に細い穴(かすれ)を開けた複合パス(外側 POSITIVE、穴 NEGATIVE)。
- 2回目: Koei Tecmo / Platinum / Capcom のロゴの作り方を参考に12案(`VARIANTS` の `build` 関数)。筆の文字(`brush`)と、フォントを輪郭にした文字(`type` / 縦書き `typeV`)を組み合わせる。
  - KT: 01 筆の忍＋Perpetua Titling / 02 筆の NINJA＋白い忍(KSO) / 03 金の忍者(KSO)＋NINJA
  - PG: 04 Bodoni の SHINOBI＋線だけの大きな忍 / 05 Acumin の NINJA を斬って上白・下赤 / 06 横の切れ目で速さ / 07 ステンシル風の忍(Noto Sans JP Black)
  - CP: 08 Old English の SHINOBI(赤のグラデ) / 09 鋼の NINJA(Trajan) / 10 縦書きの忍者＋縦の NINJA / 11 荒い筆の忍＋赤い版ずれ / 12 極太明朝の忍を斬る
  - 道具: `paint`(色 / グラデの段 / ふち)、`slash`(斜めに斬ってずらす)、`clipTo`(帯の部分だけ残す)。
- 3回目: 2回目の 02・03・04・05・09・10 が好評だったので、その6つを作り込んだ(`R3_〜`。今の `VARIANTS` はこの6つだけ、2回目の出力は `out/round2/` に移した)。
  - `fx(item, {glow, shadow, extrude, rim, outline, emboss})`: 本体の後ろに 光(ぼかし) / 落ち影 / 押し出し / 赤い縁 / ふち / 面取り(明暗を斜めにずらした複製) を重ね、まとめたグループを返す。**fx の後で本体だけ動かすと重ねた物が残るので、配置してから fx を呼ぶ**。
  - ぼかしは `applyEffect('<LiveEffect name="Adobe PSL Gaussian Blur">…')`。グラデの段に3つ目の値を書くと不透明度。
  - 筆の文字に `spray`(払いの先に細長いしずく)。`strokeAt` で好きな形の1画(円相・刃のような線・縦の帯)。`cutLine` は斬った線の光。
  - 02 赤い筆の NINJA(グラデ・押し出し・斬り・白い忍に赤い光) / 03 金の忍者(面取り・影・赤い円相・刃の線つき副題) / 04 Bodoni の SHINOBI(細い線・消えていく大きな忍・縦のシノビ・O を斬る線) / 05 斬った NINJA(押し出し・斬り口の光・忍の札) / 09 鋼の NINJA(面取り・黒と赤の縁・後ろで光る忍) / 10 縦の忍者(赤い筆の帯・NINJA・朱の印)。
- 出力: `../tools/TitleLogoGen/out/` に案ごとの透過PNG・暗い背景の `_preview.png`・手直し用の `.ai`(1600x800)。**作り直すと .ai も上書きされる**。
- ハマった所: 大きい座標で組むと Illustrator のキャンバス(約16000pt)を超えて消える → 小さく組んでから resize。穴の点に NaN が混ざると画ごと消える。
  マスク(クリップ)は複合パスが使えない → 帯ごとに複製して1本のパスで切る。マスクの大きさがグループの大きさになるので、マスクは文字の外枠で切っておく(大きいと全体の縮小に巻き込まれて小さくなる)。
  マスクのパスに塗りを付けると四角が見えてしまう → `paint` は `clipping` のパスを飛ばす。

### 2026-11-11 確殺の対象を足元の高さの差で絞る
- `LockOnManager::TryPartBrokenTarget`: プレイヤーと敵の足元(`GetRigidBody().GetPos().y`)の高さの差が `kPartBrokenMaxHeightDiff`(50)以上の敵は候補から外す。
- 外すほう(`CheckPartBrokenTarget`)も同じ: 高さの差が50以上になったら対象から外す(距離の判定の前)。距離と違って余裕(margin)は付けていないので、ちょうど50前後の段差だと出たり消えたりするかもしれない。
- Debug(x64)でビルドは通った。ゲームでの確認はまだ。

### 2026-11-12 リザルト画面(NG4 のリザルトを参考に)
- 配置: 左=ランクのハンコと総合スコア、中央左=足す項目(技・切る数・クリアタイム)、中央右=倍率(アイテム・死亡)、右=テクニックの詳細データ(コンボ・部位破壊・確殺・暗殺・スキル技・スキル血殺・真必殺技)、下=A 次へ / Y リトライ。
- 点: `総合 = (技 + 切 + 時) × 道 × 死`。`Battle/ResultRecorder.h/.cpp` の `ResultData` が計算する(値は .cpp 先頭と関数内の表。全部仮)。
  - 技 = 最大コンボ×20 + 技ごとの点×回数(部位破壊300・確殺800・暗殺800・スキル技150・スキル血殺1000・真必殺技1500)。上限なし。
  - 切 = 倒した数 / 配置CSVの敵の数 × 20000。時 = 目標(`StageInfo::targetClearSec`、今は全部300秒)以内なら20000、目標の3倍で0。
  - 道・死 = 1回ごとに -0.1(最低0.5)。**アイテム・死亡の仕組みが無いので、今はいつも0回(×1.0)**。
  - ランク: C 下忍 / B 中忍(20000〜) / A 上忍(32000〜) / S 極忍(40000〜) / SSS 鬼忍(46000〜)。(11/13 頭領・影から改名。超忍は NG4 の最上位なので使わない)
  - ランクの紋章(SSS・S・A・B・C)の案: アルファベットは Manufacturing Consent(OFL、ゲームに同梱できる)、筆の漢字を半分重ね、後ろにひし形の格子・網点・色ずれ。色は C 銅 / B 鋼 / A 金 / S 血の赤 / SSS 白銀＋赤い光、上ほど飾り(斬撃・火花・血しぶき)が増える。紋章の漢字は「忍」を外した1文字(下・中・上・極・鬼)。イメージは Artifact「ランク紋章案」。
  - (11/13)**紋章をゲームに入れた**。`data/UI/Result/rank_0_C.png` 〜 `rank_4_SSS.png`(768px、透明な背景。番号は `CalcRank` と同じ)。
    作り直しは `../tools/RankEmblemGen/MakeRankEmblem.ps1`: `rank_emblem_gen.html`(Artifact と同じ描き方の canvas)を Edge のヘッドレスで開き、`--dump-dom` で出した PNG を保存する。フォントは Google Fonts から読むのでネットが要る(Manufacturing Consent・Yuji Boku とも OFL)。
  - `ResultUI::DrawStamp` は紋章の画像を `DrawRotaGraphF` で描くだけになった(上から押す・揺れはそのまま)。乗算済みアルファで読み(`LoadEmblem`)、`DX_BLENDMODE_PMA_ALPHA` で描く。大きさは `kEmblemSize`(320)、中心は `kStampX/Y`(196, 232)。
    前の仮のハンコ(四角の枠・縦書きの文字・`ScreenBlood/splat` の墨)とハンコ用のフォントは削除。
  - ハンコをやめたので、ランクの名前は「クリア評価」の線の右に出す(紋章が当たってから)。
  - `-result` で撮って S(極忍)の紋章が出ることを確認した。ほかの4つのランクはゲームの画面ではまだ見ていない(PNG は5枚とも書き出せている)。
- 記録: `ResultRecorder`(`BattleManager` が持つ。`GetResultRecorder().lock()`)。クリアタイムは `BattleManager::Update` で実フレームを数える(ポーズ・フォトモード中は数えない)。
  コンボは攻撃が当たるたびに+1、90F当たらないか被弾で0(`AttackCol` / `Player::OnDamage`)。技は `EnemyBase::OnDamage`(部位破壊)、`PlayerStatePartBrokenKill::Enter`、`PlayerStateAssasin` / `AirAssasin::Enter`、`PlayerStateSkillAttack::Enter`、`Player::StartSkillKessatsu`、`AttackCol` の必殺技の開始で数える。
- `SceneMain`: フェードアウトが終わったら `ResetScene<ResultScene>(stageType, result)`。
- `UI/ResultUI.h/.cpp`: 描画と出る順番(実フレーム、.cpp 先頭の `k〜Start`)。背景(ステージセレクトの MenuUI と同じ。色＋格子・流れるドット・周辺減光) → 上の帯 → 線 → 技(詳細データが上から) → 切 → 時 → 倍率 → 総合 → ため(暗くする) → ハンコ(上から押す・揺れ・墨のはね) → 新記録 → ボタン。約5秒。
  - A でスキップ: 1回目はためまで、2回目は最後まで。ボタンが出たら A でステージセレクト、Y でリトライ(Now Loading を出して同じステージ)。
  - ハンコは文字を1文字ずつ回して縦に並べる(`DrawRotaStringToHandle` の縦書きは回転の中心が合わなかった)。上のランクほど揺れと墨のはねが強い。墨は `ScreenBlood/splat_0〜2`。
  - Windows の `DrawText` マクロとぶつかるので、文字を描く関数は `DrawLabel`。
- 自己ベスト: `Save/BestScore.txt`(1行に「ステージ番号 スコア」)。超えたら「新記録」を出して保存。
- **起動の引数 `-result`** でリザルトだけを仮の結果で開く(`ResultScene::MakeDebugData`。自己ベストは保存しない)。
- 確認: Debug・Release のビルドは通った。`-result` で画面を撮り、出る順番・ハンコ・揺れを確認した。一時コードでステージ1を150Fで終わらせて、実際の記録(0 / 34体・2.50秒)が出ることも確認した(一時コードは消した)。
- (追記)最初はゲームの最後の画面をぼかして背景にしていたが、ステージセレクトと同じ背景にした(見た目をそろえる・PNG に差し替えやすくするため)。画面の取り込み(`m_resultBgHandle`)と引数の bgHandle は削除。ドットは `m_bgFrame` で流すので、スキップしても飛ばない。あとでステージごとの背景 PNG にする案あり。**実際に遊んでクリアしての確認はまだ**(技の数え方が合っているか、リトライ)。

### 2026-11-20 ポーズ・リザルトへのトランジション案(会話で検討・まだ作っていない)
- 今: ポーズは黒の半透明(`PauseScene.cpp` の `kDarkenAlpha` 164)をフェードで重ねるだけ。クリアは `SceneMain` で30F(`kFadeFrame`)黒にフェード → `ResetScene<ResultScene>`。
- 参考: プラチナゲームズの NG4 開発ブログ「UIのデザインについて」(https://www.platinumgames.co.jp/magazine/detail/?id=21_99)。記事から使える手法:
  - 出るときは少し長め・消えるときは短め。イーズアウト(速く動き出してゆっくり止まる)が基本
  - 「忍が独自に作った端末」の設定から、遷移の瞬間にドット模様・歪み・画面の湾曲で画面を不安定にする。色は赤と黒(単色モニター風)
  - メインメニューを開くときに自作の四字熟語(忍邪断滅)を一瞬出してテンポを作る。上下の格子を前後に動かして奥行き
  - リザルトは直前の画面に上下から帯がかぶさり、「データベースにアクセス」している演出で章の終わりをはっきりさせる
  - 選んでいるボタンだけを揺らす(動くもの・止まっているもののルールを分ける)。上下に流れる装飾で雨
  - 記事の動画は見ていない(文章から再現した案)
- **原作(NG4)に寄せる方針**。ただし寄せるのは手法まで。四字熟語・家紋・エンブレム・ヤクモの目元の絵などは使わず、自作の言葉・紋にする(例: ポーズで「残心」を一瞬出す)。
- 動くモックアップ: `../tools/TransitionMock/transition_mock_ng4.html`(ブラウザで開く。ポーズ6案・リザルト6案、1/4の速さで再生もできる)
  - ポーズ(何度も開くので0.2秒前後、閉じるのは0.1秒):
    1 端末の電源(横一本の線につぶれてから開く 0.24秒) / 2 文字の雨(漢字の列が流れ落ちて覆う 0.4秒) / 3 お札(中央に叩きつけ→扉のように左右に開く 0.42秒、長いので0.3秒に詰めるか初回だけ) /
    4 格子が重なる(上下から三層の格子がずれて入る 0.28秒) / 5 走査線(赤い線が上から下へ、通った所から赤黒に 0.25秒) / 6 ドット化(粗いドットに崩れて赤黒に 0.2秒)
  - リザルト(一度きりなので1秒くらいかけてよい):
    A 縦のシャッター(細い縦帯が上下交互に落ちて閉じ、反対へ抜けて開く。閉じた所に「任務完遂」) / B 刃の帯(スローで寄る→刀の通る細い帯が横切る→帯が広がって覆う) /
    C 記録を転送(画面が四角いドットに分かれて上の行から吸い上げられる。裏で照合のログ) / D 記録映像になる(クリアの画面が縮んで「記録映像」の窓に収まり、横一本の線に消えてリザルト) /
    E 流れる文字の柱(文字の柱が一本おきに上下から流れ込んで覆い、反対へ流れ去る。記事の「煉獄」画面から) / F 紋を押す(自作の紋を叩きつけて揺れ、紋から円が広がってリザルト)
  - その前に出した案(モックアップには入れていない): ポーズの「墨色化」「筆の帯」「端末ノイズ」、リザルトの「スロー→画面を斬る(タイトルのロゴを斬る演出とそろう)」「上下の帯と一文字」「墨のにじみ」「最後の画面をリザルトの背景に残す」「血振り・納刀のカメラ演出の「チン」で遷移」。原作風の基本形は「ポーズ: 赤黒＋ドット・横ずれ・湾曲0.12秒→漢字を一瞬→上下の格子のメニュー」「リザルト: 赤黒に湾曲→上下の帯で閉じる→照合のゲージと流れる文字列→帯が開く。数字は回ってから止まり、ランクは最後に押す」
- 組み合わせの目安: ポーズは軽い 1・5・6 のどれか、リザルトは C か D(記事のデータベースに近い)、とどめの気持ちよさを残すなら B か F。ポーズ5＋リザルトCのように「端末がデータを読む」でそろえると統一感が出る。
  - 気になる点: タイトル・リザルトのアイコンや紋章は筆・墨の和風。赤黒サイバーに寄せるなら「ゲーム中の端末UIは赤黒サイバー、タイトルとリザルトの紋章は筆」のように使い分けを決める。
- DxLib での作り方の目安:
  - 赤黒の単色: `GetDrawScreenGraph` で画面を撮る → `GraphFilter` の MONO → 赤を `DX_BLENDMODE_MULA` で重ねる(またはシェーダー)
  - 湾曲・横ずれ・走査線の境目: 画面を横に細く切って `DrawRectExtendGraph` で行ごとに幅・位置を変える
  - ドット化: 撮った画面を小さく縮めて `SetDrawMode(DX_DRAWMODE_NEAREST)` で引き伸ばす
  - シャッター・文字の柱・転送: 四角を並べて時間をずらして動かすだけ(シェーダー不要)
  - リザルトで画面を撮る場合、前に消した `m_resultBgHandle` のような取り込みを `SceneMain` のフェードアウト前に戻す必要がある

### 2026-11-12 チュートリアルの設計(会話で決めた・まだ作っていない。ユーザーが自分で書く)
- 方針: **遷移表(`PhaseStage〜.csv`)をチュートリアルの台本にする**。「いつ出すか」は PhaseManager、「何をどう見せるか」は TutorialScene。`TutorialManager` は作らない(待ちの列・「もう見た」の印・出してよいかの判定を別に持つと、遷移表と二重になるため)。
  チュートリアルは専用のステージ(タスク表の「チュートリアルシーン」)なので、表の順に1回ずつ出るだけで「もう見た」の印は要らない。
- 後ろを止めるのは PauseScene と同じく `PushScene`(SceneController は一番上だけ Update、全部 Draw)。SceneMain が止まるので、BattleManager・PhaseManager・エフェクトの更新とクリアタイムも止まる。タイムスケール0で止める案はやめた(実フレームで動くものが止まらない)。
- 遷移表の書き方(列 `eventParam` / `eventDelay` を足す。eventDelay 空欄は0):
  ```
  #from,condition,param,intParam,to,event,eventParam,eventDelay
  0,Start,,,1,Tutorial,Move,60     ← フェーズ1を始めて60F後に Move
  1,AllDead,,,2,Tutorial,Attack,30
  ```
  待つためだけに Timer の行(=フェーズ)をはさむのはやめた(敵配置のフェーズ番号がずれる・敵のいないフェーズは AllDead がすぐ成り立つ)。
- 流れ: CSV → `PhaseTransition::eventParam / eventDelay`(DataManager で読む) → `PhaseManager::ChangePhase` で `m_tutorialId` / `m_tutorialDelay` を覚える
  → `IsTutorialReady()`(`!m_tutorialId.empty() && m_phaseFrame >= m_tutorialDelay`) → SceneMain の NormalUpdate の最後で、`IsTutorialReady() && CanOpenTutorial()` なら `PushScene(TutorialScene(controller, TakeTutorial()))`
  → TutorialScene が `Tutorial.csv` の同じ id の行(ページ)を集めて表示、A で送って最後に `PopScene`。
  - `PhaseEvent::Tutorial` を足す。`ChangePhase` は行ごと(`const PhaseTransition&`)受け取る形にする(F4 のデバッグの呼び出しは None の行を渡すか、今の版を残す)。
  - **頼みは BattleManager ではなく PhaseManager に持たせる**: Start の行の ChangePhase は BattleManager を作る前に呼ばれ、`GetBattleMgr` の assert に当たるため。待つ数も `m_phaseFrame` をそのまま使える(実フレーム。ポーズ中は進まない)。
  - `CanOpenTutorial()`: 血殺中(`GetIsUltimating`)・イベント中・暗殺・確殺の最中でないか(最後の1体を血殺・暗殺で倒すと演出の途中でフェーズが変わるため)。出せなければ頼みが残り、出せるようになったフレームで出る。
  - Push は PhaseManager の Update の中でしない(リザルトの ResetScene と同じ理由)。
  - 1つのフェーズで2回出したくなったら、そのとき頼みを1つから列にする。
- `Tutorial.csv` の案: `#id,page,type(Image/Movie),file,title,text`。全部のチュートリアルを1つのファイルに書き、**1行=1ページ**。
  ```
  Move,0,Image,move.png,移動,左スティックで移動します
  Move,1,Movie,move_dash.mp4,ダッシュ,RBを押しながら…
  Attack,0,Movie,attack.mp4,攻撃,Xで弱攻撃、Yで強攻撃
  Attack,1,Image,combo.png,コンボ,つなげると…
  ```
- **DataManager の読み込み**(PhaseFlow と同じ置き方):
  - 1行分の構造体 `TutorialPageData { id, page, type, file, title, text }`(文字のまま)。
  - `LoadTutorial()`: `LoadRawCsv` で1行ずつ分けて `m_tutorialPages` に詰める(起動時か SceneMain で1回)。
  - `GetTutorialPages(id)`: `m_tutorialPages` から id が同じ行を集め、page の小さい順に `std::sort` して返す(例: "Attack" → 0,1 の2ページ)。
  - DataManager は文字を返すだけで画像は読まない。`file` を `LoadGraph` で読んで自分の `Page`(ハンドル付き)に入れ、解放するのは TutorialScene。
  - 簡単にするなら: CSV をページ順に書くと決めて、page の列と並べ替えをなくしてもよい(上から同じ id の行を集めるだけ)。
- **TutorialScene の作り**(`Scene/TutorialScene.h/.cpp`、PauseScene と同じくメンバー関数ポインタで Update / Draw を切り替える):
  - 流れ: コンストラクタ(id のページを集めて画像・動画を読む)→ FadeIn(10F で後ろを暗くしてパネルを出す。入力は見ない)→ Normal(A / 右で次、左で前、最後のページで A → FadeOut)→ FadeOut(10F で消して `PopScene`。この後はメンバーを触らない)→ デストラクタで `DeleteGraph`。
  - メンバーの案: `struct Page { PageType type(Image/Movie); int handle; std::string title, text; }`、`std::vector<Page> m_pages`、`m_pageIndex`、`m_frame`(フェード用、実フレーム)。関数 `ChangePage(next)`(動画を止める・頭から流す)/ `UpdateMovie()`(ループ)/ `DrawPage(rate)`(rate=出具合0〜1。FadeIn / Normal / FadeOut の Draw はこれを rate を変えて呼ぶだけ)。
  - ページは `DataManager::GetTutorialPages(id)`(同じ id の行を page 順に返す)。画像も動画も `LoadGraph` で読めるのでハンドルは1つ。数ページなので全部コンストラクタで読む。
  - **入力は自分で `Input::GetInstance().Update()` を呼ぶ**(下の SceneMain が止まっているので。PauseScene の NormalUpdate と同じ)。
  - 描画: 後ろの SceneMain は SceneController が先に描くので、黒を半透明で重ねて暗くする(PauseScene の NormalDraw と同じ)。パネル・見出し・画像/動画の枠・説明・「1 / 3」・下にボタンの説明(A 次へ / 最後は閉じる)。枠や文字は MenuUI の素材(frame9・游明朝・DrawTiled)を使い回すと見た目がそろう。
  - 作る順番: 画像1枚・ページ送りなし・A で閉じる → Push / Pop と入力を確かめる → ページ送り → 動画。
- 動画: `LoadGraph("〜.mp4")`(または OpenMovieToGraph) → `PlayMovieToGraph`、描くのは `DrawExtendGraph`。ページを離れるときは `PauseMovieToGraph`、入るときは `SeekMovieToGraph(h,0)` → 再生。ループは `GetMovieStateToGraph` が0(止まった)なら頭に戻して再生。読み込みは TutorialScene のコンストラクタ、解放はデストラクタ。mp4 がだめなら ogv。
- 気をつけること: 閉じた A(や先行入力)がゲームに入らないか(必要なら閉じて数フレーム `SetInputBlocked`)、チュートリアル中に PauseScene が積まれないか。
- 止めずにヒントを出す型(「Yで暗殺」を出したまま遊ばせ、やったら消える)は、あとで UIBase の UI として足す(消える条件は ResultRecorder の回数など)。

### 2026-11-13 列車ステージの連結部のすき間を渡り板でふさいだ
- 前は連結部(当たり判定の床が2m切れていた)に落ちると線路の高さ(y=-170)の見えない床に立っていた。7か所に渡り板を置いて落ちないようにした。コードは変えていない。
- Unity の `TrainStageTool.cs` に `Tools > Train Stage > Add Gangway Plates` を足した。隣の車両の床(回っていない薄い当たり判定の箱)で、すき間(0.01〜3m)をはさんで向き合い高さがそろう端を探して、見た目と当たり判定の板を置く。
  - 見た目は `grid_floor` を2m単位で貼った厚さ0.1mの板(メッシュは `Assets/TrainStage/Gangway/*.asset`)、当たり判定は厚さ0.35mの箱。両側のデッキに0.05m差し込む。どちらも `TrainStage/Gangway`・`TrainStage_Collision/Gangway` にまとめる。
  - 押すたびに Gangway を消して作り直すので、車両を動かしたらもう一度押して 2. Export。
- 置いたのは9枚: y=0 が7か所全部、上りスロープ–4両目と4両目–下りスロープは屋根の高さ(y=6.02、幅 x=±4)も。屋根の高さの板に手すりは無い(横から落ちても下の板に着く)。
- 確認: `probe.exe` で TrainStageCol.mv1 の連結部(z=1950/4150/8397/10597/14844/17044/21291、x=0/600/-750)が全部 y=0(屋根の2か所の中央は y=602)。`preview.exe` で見た目もつながっている。**実際にゲームで歩いての確認はまだ**。

### 2026-11-13 UIのフォントを1か所にまとめた(UIFont)
- `UI/UIFont.h/.cpp`(vcxproj/filters に登録)。`UIFont::Create(size, thick, fontType, edgeSize)` が `CreateFontToHandle` の代わりで、フォント名は .cpp 先頭の `kFontName`(今は `游明朝`)。**フォントを変えるときはここだけ直す**。
- 置き換えた所: `MenuUI`(ステージセレクト)、`ResultUI`、`AssasinTargetUI`、`GuardBreakChanceUI`(「ガードブレイク」の文字。Yの文字の Arial はそのまま)、`TitleScene`。**新しくUIで文字を出すときも `UIFont::Create` を使う**。
- 一度 FOT-マティス(Adobe Fonts)にして画面で確認したが、ユーザーの判断で游明朝に戻した。見た目は前と同じ(太さもそのまま)。
  - Adobe Fonts のフォントはアプリに入れて配れない(公式 FAQ)。使うなら、フォントを追加した PC でだけ表示される形になる。
- Debug・Release のビルドは通った。

### 2026-11-13 チュートリアルシーンの土台(TutorialScene)
- `Scene/TutorialScene.h/.cpp`(vcxproj/filters に登録)。PauseScene と同じく `PushScene` で上に積み、自分で `Input::Update` する。FadeIn 15F(後ろを暗くする) → Normal(B でフェードアウト) → FadeOut 15F → `PopScene`。
- 仮の入口: ステージセレクトで **Y** を押すと `"Move"` を積む。あとで SceneMain から id を渡して積む形にする。
- (追記)**内容の読み込みとページ送り**:
  - `data/Tutorial/Tutorial.csv`(Shift-JIS・CRLF、`#id,page,type,file,title,text`。説明に半角の `,` は使えない)と仮の画像 `move_0/move_1/attack_0.png`(640x360)。
  - `DataLoader/TutorialPageData.h`(1行分)、`DataManager::LoadTutorial()` / `GetTutorialPages(id)`(id が同じ行を page 順に返す)。
    **`LoadAll` は SceneMain::Init でしか呼ばれない**ので、ステージセレクトでも使えるように `Application::Init` の `LoadCommon` の後でも `LoadTutorial` を呼ぶ(LoadAll の中の呼び出しも残してあり、ステージに入るたびに読み直す)。
  - `TutorialScene(controller, id)`: コンストラクタで画像を `LoadGraph`、デストラクタで `DeleteGraph`。id が CSV に無いと assert。
  - A / → で次、← で前、最後のページの A と B で閉じる(`StartFadeOut`)。タイトル・画像(320,140 から 640x360)・説明・「1 / 2」・右下に操作。座標は画面のピクセルのまま(.cpp 先頭)。type(Movie)はまだ見ていない。
- Debug(x64)でビルドは通った。起動してキーを送り、ステージセレクト → Y → 1/2 → A → 2/2 → ← → 1/2 → B で閉じる、を画面で確認した。

### 2026-11-13 フェーズの進行でチュートリアルを開く(途中・ユーザーが実装中)
- 目標: 列車ステージに入って60F後に「Move」を開く。遷移表の行 → PhaseManager が頼みを覚える → `m_phaseFrame` が待つ数に届いたら SceneMain が `PushScene`。
- **済み**:
  - 手順1: `data/Stage/PhaseFlow/PhaseStage004.csv`(列車)。見出しに `eventParam,eventDelay`、Start の行を `0,Start,,1,Tutorial,Move,60`。ほかの行は event の後ろの空の2列をそのまま使う。
  - 手順2: `PhaseEvent::Tutorial`、`PhaseTransition::eventParam`(id) / `eventDelay`(フレーム)。
  - 手順3の一部: `PhaseFlowColumn` に `EventParam` / `EventDelay`、`StringToPhaseEvent` に `"Tutorial"`。
- **次(手順3の残り)**: `LoadPhaseFlow` で2列を読む。
  - eventParam: `t.param = ...` の下で `tokens.size() > EventParam` なら入れる(空でもそのまま)。
  - eventDelay: try の中(intParam の後)で `tokens.size() > EventDelay && !empty()` なら `std::stoi`(空の文字を stoi に渡すと catch で行ごと消える)。
  - 確認: 列車ステージで Start の行の `ChangePhase` にブレークポイント。eventParam "Move"・eventDelay 60。
- **手順4**: PhaseManager に頼みを持たせる。
  - `ChangePhase(int next, PhaseEvent event, const std::string& eventParam = "", int eventDelay = 0)`(デフォルト付きなので F4 の2か所は直さない)。遷移表から呼ぶ2か所(Init の Start・Update)は `t.eventParam, t.eventDelay` も渡す。
  - switch の `case PhaseEvent::Tutorial` で `m_tutorialId` / `m_tutorialDelay` に入れる。
  - `IsTutorialReady()`(`!m_tutorialId.empty() && m_phaseFrame >= m_tutorialDelay`)、`TakeTutorial()`(id を返して空にする)。
- **手順5**: `SceneMain::NormalUpdate` の最後、`GetIsBattleEnd()` の if の `else if` で `IsTutorialReady() && CanOpenTutorial()` なら `PushScene(TutorialScene(m_controller, TakeTutorial()))`。PhaseManager の Update の中では Push しない。
  - `CanOpenTutorial()`(SceneMain の private): 血殺中・イベント中・暗殺中・確殺中は false(頼みは残り、終わったフレームで開く)。
- **手順6**: 確認(約1秒後に出る・出ている間は全部止まる・閉じた A で攻撃しない・eventDelay 空欄ならすぐ出る)。確認が済んだらステージセレクトの Y の仮の入口を消す。
- 注意: `StringToPhaseEvent` が "Tutorial" を知らないと Start の行が読み飛ばされ、列車ステージで「遷移表にStartの行がありません」の assert になる(今は足してあるので止まらないはず。未確認)。頼みは1つだけ(開く前に次の Tutorial のフェーズへ進むと上書き)。Tutorial.csv に無い id は開いたときに assert。

### 2026-11-15 フェーズで開く扉(Gate)・列車の通路車両の扉
- 方針(会話で決めた): 区画の間に扉を置き、フェーズをクリアしたら開く。列車ステージの通路車両の扉から始めた。ステージ1(大門・閉じた部屋のシャッター・地下鉄のドアなど)は次。
- `Stage/Gate/GateData.h` / `Gate.h/.cpp`(vcxproj/filters に登録)。`Collider` 継承、扉1枚=1つ。
  - **閉まる条件は扉の CSV に書く**: `closePhase <= 今のフェーズ < openPhase` の間だけ閉(フェーズ -1(終わり)は開)。遷移表・PhaseManager は変えていない。F4 などでフェーズを飛ばしてもずれない。閉じ込め(入ったら後ろが閉まる)も closePhase で書ける。
  - 開き方: `openMove`(移動、扉の向き基準)と `openScale`(大きさ)へ、`delayFrame` 待ってから `moveFrame` かけて動く(smoothstep、タイムスケールで進む)。スライド・巻き上げ・縮めるを全部これで書く。
  - 当たり判定: `GateBox.mv1`(1m角の箱)を `colOffset` / `colHalf` に合わせて置き、`PolygonShape` で登録(ステージと同じ押し戻しの処理。カプセルと Box の押し戻しは作られていないため)。開くときは開き具合 0.3 で通れる、閉まるときは動き出したら通れない。`colHalf.x` が0なら当たり判定なし。カメラの当たり判定(ステージのモデルだけを見る)は扉を見ない。
  - `Stage`: `GameInit` の最後で `data/Stage/Gates/Stage%03d.csv`(番号は enemySpawnNumber)を読む(`LoadGates`、無ければ何もしない)。モデルはその都度 `MV1LoadModel`(小さいので System の AsyncData には入れていない)。`Draw` でステージの直後に描く(フォグ・色変えもかかる)。`UpdateGates(phase)`。
  - `SceneMain::NormalUpdate`: `m_phaseManager->Update()` の直後に `m_stage->UpdateGates(GetCurrentPhase())`(押し戻しの前)。Debug は `DrawGateCols`(赤=閉・緑=開の線枠)。
- CSV の列: `name,model,posX,posY,posZ,rotYDeg,closePhase,openPhase,delayFrame,moveFrame,moveX,moveY,moveZ,scaleX,scaleY,scaleZ,colOffsetX,colOffsetY,colOffsetZ,colHalfX,colHalfY,colHalfZ`(22列。モデルは `data/Stage/Gates/〜.mv1`)。
- **扉の見た目はステージのアセットで作る**(Blender で自作した扉は「雰囲気が違って浮いている」と言われてやめた)。
  - model は `data/Stage/Gates/` からの相対(`Cyber/Gate_〜` / `Train/TrainDoor_〜`)。**model が空の行は当たり判定だけ**(塀の横など)。
  - CSV の最後に**閉じているときの大きさ** `sizeX,sizeY,sizeZ`(省略で1)を足せる(今は使っていない)。
- **ランプ**(今はどの扉にも無い): モデルの中で自発光が赤(r≥0.5、g・b≤0.2)のマテリアルがあれば `Gate` が閉は赤く明滅、開くにつれて緑にする(`MV1SetMaterialEmiColor`)。値は `Gate.cpp` 先頭。信号機のアセット(`CP_Traffic_Light_01`)を付けるならここを使う。
- 列車ステージ(`data/Stage/Gates/Stage004.csv`): 3両目の入口(z≈4268.6、フェーズ3で開く)と5両目の入口(z≈17162.6、フェーズ5で開く)。
  **入口(幅12.4m・高さ5.7m)を赤さびの波板の仕切り(`Train/Bulkhead`、車体の横と同じ `roof_rust.png`、扉のまわりに黄黒のテープ)でふさぎ、真ん中に貨車の扉(列車のアセット `WagonDoor`、6.18m×3.8m)を左右に切った引き戸(`Train/WagonDoor_L/R`)**。開くと左右に310ずつ動いて仕切りの裏へ入る。仕切りは z=4256 / 17150(車体の端の面の6cm奥)、扉は仕切りの裏。
  - 前の版(車両の元の扉 `CorrDoors` を3本に切って重ねる)は、灰色の板で壁にしか見えず、斜めから切れ目が棒のように見えたのでやめた。
  - 当たり判定: 仕切りの左・右・扉の上はいつも閉の行(`_Bulkhead`(モデルあり)/ `_BulkheadR` / `_BulkheadTop`、model が空の行)、扉の穴は `_DoorL` の行。
  - 作り方: `../tools/GateModel/build_train_bulkhead.py`(Blender。WagonDoor.fbx を読み、表を手前(-Y)に向けて真ん中で切る。仕切りは箱で作る)→ export_x → convert flat → `copy_mat.exe ... 19,10 Bulkhead.mv1`(波板・テープの色を `TrainStage.mv1` の材質19・10と同じに)。貨車の扉は export_props.py と同じ TINT 0.8。
  - 扉の裏は面が無いので、閉じたまま車内から見ると透ける(開く前に車内へは入れないのでそのまま)。
  - 扉に合わせて**フェーズを分けた**: 1 A 1両目 → 2 B 2両目 → 3 C 3両目 → 4 D 4両目の屋根 → 5 E 5両目 → 6 F 6両目 → GameClear(`Enemies004.csv` のフェーズ・グループ、`PhaseStage004.csv`)。敵の位置は同じ。
    **Unity の TrainStageTool の 2. Export は Enemies004.csv を上書きする**ので、Unity で書き出す前に `Tools > Enemy Spawn > Import CSV...` で読み込み直すこと。
- **ステージ1**(`data/Stage/Gates/Stage005.csv`、`Cyber/Gate_〜`): Cyberpunk Megapolis のアセットを並べた扉。
  **Unity の `Assets/Editor/GateAssetTool.cs` の `ExportCyberGates`(バッチモードで動く)がモデルと CSV を両方書く**ので、扉を直すときは CSV ではなくこのツールの表(`CyberGates`)を直して流し直す:
  `Unity.exe -batchmode -projectPath ninja_motion -executeMethod GateAssetTool.ExportCyberGates -quit -logFile ...`(Unity のエディタが開いていたら閉じてから)。
  - **シャッター付きの壁 `CP_Wall_Roller_Shutters_01` を開口の幅・高さに合わせて伸ばし、開口の中(壁の面から20cm奥)に埋める**。最初は4mの壁を開口の手前に立てたり、通りの真ん中に塀(`CP_Fence_B_Gate`＋フェンス)を置いたりしたが、壁から箱が飛び出す・既存の柱や壁走りの看板とずれて「変」と言われた。塀はボス広場の後ろ(何も無い16mの道)だけ。
  - 材質 `CP_Roller_Shutters` のサブメッシュだけを `_Shutter`(原点=シャッターの上の真ん中、Y を0.04倍に縮めて巻き上げる)、残りを `_Static`(いつも閉 = 当たり判定がずっと効く)に分ける。右側の当たり判定は model が空の `_SideR` の行。横の当たり判定の高さは部品の高さ+1m(縦穴の入口に高い柱が残らないように)、シャッターは15m。
  - 壁の部品は表だけなので、閉じたまま裏から見ると透ける(閉じている間は裏へは行けない)。
  - 区画の名前(`05_` など)の子にして **`CyberStageTool.WriteX` で書き出す**(区画の色・テクスチャのコントラスト・発光の焼き込みがステージと同じ)→ `convert.exe night`。テクスチャは `CyberStage/tex` から `Gates/Cyber/tex` へ写す。
  場所は当たり判定のモデルを真上から撮った地図(`map_stage.exe`)と、線を当てて測った幅(`probe_gap.exe`)で決めた。**座標は 11/07 に曲げた後の今のステージに合わせた値なので、Unity でステージの道を動かしたら `CyberGates` の表も直すこと**。
  | 扉 | 部品 | 位置(床の真ん中) | 閉じている間 |
  |---|---|---|---|
  | PlazaExit 広場の出口(壁蹴りの縦穴、幅2.5m) | シャッターの壁 2.5×4m | (600, 0, 13220) | フェーズ0〜1(A 全滅で開く) |
  | GreatGate 大門(ぬれた通りの大門の柱の間、向き90) | シャッターの壁 9×6m | (3620, 600, 15800) | 〜3(B) |
  | Warehouse 倉庫の入口(ホロ通りの先) | シャッターの壁 6×5m | (8650, -400, 22900) | 〜5(C) |
  | Shaft2 縦穴②(工業区画の先、幅2.5m) | シャッターの壁 2.5×4m | (-2150, -100, 29890) | 〜7(D) |
  | RoomExit 閉じた部屋の東の壁の開口(向き90) | シャッターの壁 8×5m | (-980, 500, 32969) | 〜9(E) |
  | ValleyExit 谷の出口(連続壁走りの入口、幅4m) | シャッターの壁 4×4m | (6950, 0, 36908) | 〜11(F) |
  | BossBack ボス広場の後ろ(向き90) | 塀 5m+ゲート+5m、16.4m | (9450, 0, 44090) | **13(ボス戦)で閉まる**、終わり(-1)で開く |
  - 開くのはシャッターの部分(壁の約7割の幅。縦穴は1.7m、塀のゲートは2.9m)だけ。
  - 閉じた部屋の入口で閉じ込める案は、入口が床に開いた縦穴で縦の扉ではふさげないのでやめた。
- `GateBox.mv1`(当たり判定の1m角の箱、面は外向き)は `extract_door.exe` で作った。作り方の全体は `../tools/GateModel/README.md`。
- **Blender**: Steam の Blender は blender.exe が無くなっていた(フォルダだけ残っている)。**`C:\Users\tsyts\tools\blender-5.3.0-windows-x64\blender.exe`(公式の zip 版、管理者の権限なしで置いた)** を使う。`../tools/TrainStage/build_all.sh` などは Steam のパスのままなので、使うときは BLENDER を直す。
- **カメラと扉の当たり判定**(11/15): カメラの線(`CameraManager::FixStageCollision` / `IsStageHit`)は `Stage::CollCheckCameraLine` を呼び、ステージの当たり判定のモデルと扉の**カメラ用の箱**を調べて一番手前の当たりを使う。
  - カメラ用の箱(`Gate::UpdateCameraBox`、`GateBox.mv1` をもう1つ): **プレイヤー用の箱と見た目のモデルの範囲が重なった部分**(見た目だけの行は見た目の範囲、箱だけの行は箱)。プレイヤー用の箱は高さ15mなので、そのままだと何も無い所でカメラが寄るため。シャッターが巻き上がる・貨車の扉が引き込まれると一緒に縮む・動く(動いたときだけ置き直して `MV1RefreshCollInfo`)。各方向に5cm広げる(左右2枚の扉の継ぎ目の面の上を線が通ると、どちらにも当たらなかった)。
  - 囲む球と線分の距離で、遠い扉は調べない。Debug の `DrawGateCols` で水色の線枠。
  - 確認: 一時コードで閉じた扉の奥にプレイヤーを置き、カメラが扉の手前で止まる(列車 z4339・ステージ1 z13261)こと、開くと開口を通って後ろへ戻る(列車 z4117・ステージ1 z13017)ことをログと画面で確認した。
- **当たり判定の重さ**: CollisionManager は全部の組み合わせを毎フレーム調べるので、扉(ステージ1は20行)も全員と調べていた。`PolygonShape::SetBoundSphere`(扉の箱を囲む球)を足し、`CollisionChecker::IsFarFromPolygon` で相手(今の位置〜次の位置、カプセルの長さ・半径込み)が球より遠ければポリゴンを調べない。ステージの当たり判定は球を持たないので今まで通り。
  Release のベンチ(スタート地点・待ちなし)で、扉あり/なしの1フレームの処理は ステージ1 0.40 / 0.32ms、列車 0.43 / 0.41ms(当たり判定 0.10 / 0.05ms。計測の細かさが0.1ms なので差はほぼ無い)。
  ユーザーが遊んだ記録でも処理は軽く、カクッとした瞬間(約15回/15分)は全部 `Wait`(モニターの更新を待つ所)から戻るのが遅れたもので、扉とは関係ない(前からある問題。下の「カクつきの本当の原因」で直した)。

### 2026-11-15 カクつきの本当の原因 = 絵を出すタイミングが Windows の画面の合成とぶつかっていた
- **画面に実際に出た更新**を測るツールを作った(`../tools/FrameCheck/dupmon.exe`。Desktop Duplication で、ゲームのウィンドウの範囲が書き換わった時刻を記録。使い方は README)。
  CPU 側の記録(FrameSpikes の period)では35秒で5回しか出ていなかったが、**画面では同じ絵が2回出た所が35秒で25〜49回**あった。間隔は 16.7ms の間に、4ms・12〜14ms の短いものと 26〜30ms の長いものが組で混ざっていた。
- 原因: モニターの更新(WaitForVBlank)の直後に起きて約1msで ScreenFlip していたので、Windows(DWM)が画面を合成するタイミング(更新の直後)とぶつかり、1回前の合成に間に合ったり1回後になったりしていた。
- **直したこと**: `Application::Run` で、更新を待ってから**8ms たつまで待って ScreenFlip** する(`WaitPresentTime`、`kPresentDelayMicroSec` = 8000。高精度の待てるタイマーで眠り、最後の1.5msだけ回す)。区切り `PresentWait` が増えた。VBlank / WaitVSync の待ち方のときだけ。
  - 起動の引数 `-presentdelay=ミリ秒` で変えられる。35秒で同じ絵が2回出た回数: 0ms 49回 / 4ms 14回 / **8ms 0〜1回** / 10ms 0回 / 12ms 2回(次の更新に近すぎる)。
  - CPU に負荷(論理コア28本を回す)をかけても、0ms 51回 → 8ms 2回。
  - 既定のままで Release・Debug とも 35秒で0回。遅れの目安(F2 の Lag)は 33.5ms のまま(表示されるのは前と同じ「次の合成」)。処理が8msを超えるフレームは待たずにすぐ出す。
- 試してだめだったもの: ScreenFlip を VSync あり＋`SetMaximumFrameLatency(1)`(DXGI の表示の列で待つ)にすると、画面の更新の間隔がばらばらになり、1秒止まる所も出た(消した)。
- まだ分からないこと: Release で `Update`(SceneMain の区切りの後)が1回だけ 16ms かかったフレームがあった(11/03 にも20msが1回)。何をしているときかはまだ調べていない。
- 確認: Debug・Release(x64)のビルドは通った。一時コード(撮る位置を `Log/GateShots.txt` から読む)で両ステージの扉をプレイヤーの目の高さで表・斜め・裏から撮り、開口に収まっていること、列車の扉が仕切りの裏へ引き込まれること、広場の出口が巻き上がることを確認した。押し戻しは 列車 4240 → 4205、ステージ1 13190 → 13148、開いた後は扉の位置に立てる(一時コードは消した)。**実際に遊んでの確認はまだ**(敵が扉に引っかからないか、音、扉を開けたときにカメラを向けるかは未対応)。

## 10/27 やること: 背中の腕の切り離し Step2〜
**手順とコードは全部 `../進捗/背中の腕の切り離し_手順.md` に書いてある。** ここは順番と進み具合だけ。

今の状態(10/27): 1-1〜1-5 は済み(1-1・1-2 はユーザー、1-3〜1-5 は Claude。ビルドは通った)。次は 1-6(ゲームで確認)。

- [ ] **Step2 腕を切り離して上げ、戻す(見た目だけ)**
  - [x] 1-1 `BossArm.h` の private に関数の宣言3つ(`CalcDetachedSpineMatrix` / `CalcDrawSpineMatrix` / `LerpMatrix`)
  - [x] 1-2 `BossArm.cpp`: include、Update の位置、Draw の背骨、ReturnToIdle、追加の関数5つ(`Detach` / `RequestReturn` / 上の3つ)
  - [x] 1-3 `BossArmDetached`(新規、`BossPirate/State/`): 回りながら300上がって浮く
  - [x] 1-4 `BossArmReturn`(新規、`BossPirate/State/`): 30Fで背中へ戻って Idle
    - `std::min` は windows.h の min マクロとぶつかるので `(std::min)(...)` と書く(Animation.cpp と同じ)
    - ImGui の Boss Arm Editor の Idle ボタンを `ReturnToIdle()` にした(切り離し中に押しても背中に戻る)
  - [x] 1-5 `BossGuardBreak.cpp` の TODO のコメントを外す
  - [ ] (未解決)ガードブレイクのよろめき中に遷移する件。原因2つ(ガードブレイクアタックの例外・型の判定が BossGuardBreak)。手順書の「4.」(Enter で `Detach`、Exit で `RequestReturn`)
  - [ ] 1-6 ビルド → ゲームで確認(F4 を2回で R1、弱攻撃でガード → 強攻撃でブレイク。Guard ボタンでは腕は動かない)
- [ ] **Step3 浮いている腕に当たり判定**(Step2 が動いてから)
  - 先に決める: ブレイク後の Y の打ち上げはボスと腕のどちらを狙うか / 腕のダメージはボスの HP か別の HP か / 空中コンボ中に戻せと言われたら待つか
  - 調べた結果と案は手順書の「2.」(10/27)。要点: やられ判定(HitCol)だけ作る / 位置は腕の真ん中 / OnDamage は腕用 /
    `m_isFloor` の初期値が true なので切り離し中は `SetIsFloor(false)` / 空中で入力なしだと地上のボスを狙い続けるのを直す / 戻ったら内部ターゲットから外す
- [ ] そのあと: BossBase(R0 / R1 の共通部分をまとめる) → 攻撃2種の追加

---

## TODO / 次にやること
- [ ] **奪った武器(StolenWeapon)の「跳ね上がり〜手に来るまで」をボスと雑魚で分ける**(12/02。ユーザーが自分で書く)。今は `StolenWeapon.cpp` の `kDetachFrame`(20F)・`kToHandFrame`(25F)が剣・RPG7・ガトリングで共通
  - `StolenWeapon.h` の protected に `virtual float GetDetachFrame()const;` / `virtual float GetToHandFrame()const;`。`.cpp` で今の定数を返す(雑魚の値)
  - `UpdateDetach` の `kDetachFrame` → `GetDetachFrame()`、`UpdateToHand` の `kToHandFrame` → `GetToHandFrame()`
  - `KingmechGatlingWeapon.h/.cpp` で override し、先頭の無名 namespace に `kBossDetachFrame` / `kBossToHandFrame` を足して返す
  - 注意: Detach の間に投げのフレーム(`useFrame`)が来ると `Use()` が無視され、`PlayerStateWeaponUse` の `m_isUsed` が true になるので剣が空中に残る(ガトリングは `ReturnToOwner` で投げる)。投げのモーション側(`kThrowAnimSpeed` / `kThrowFrame`)は武器ごとの .cpp で別々に変えられる
  - 跳ね上がりの高さも分けるなら `GetJumpSpeed()` / `GetGravity()`。`kJumpSpeed` はコンストラクタで使うので、派生のコンストラクタで `m_vel.y` を入れ直す(基底のコンストラクタの中では派生の仮想関数は呼ばれない)
- [ ] **列車とステージ1の間のステージ**(11/21 の決定: 高架下・操車場 → 地下鉄の駅 → 通り → ビルの屋上 → 飛び降り)。まず Unity のアセットで素材探し
- [ ] 列車のエンディングの抜けた後の景色(11/21)を、最後のフェーズを倒して・プレイヤーを動かして確認(柱の根元・列車の下の見え方)
- [ ] ポーズ・リザルトへのトランジション(11/20 の案)からどれにするか決めて作る。モックアップは `../tools/TransitionMock/transition_mock_ng4.html`
- [ ] チュートリアル(11/12 の設計)を作る: PhaseFlowData に Tutorial と列2つ → DataManager で読む → PhaseManager の頼み → SceneMain で Push → TutorialScene(まず画像1枚、そのあと動画・ページ送り)
- [ ] リザルト画面(11/12)を実際にクリアして確認: 技の回数が合っているか(スキル技が1回の技で何回も数えられないか)、リトライ、点数とランクの境目の調整、ステージごとの目標タイム、アイテム・死亡の仕組みができたら `ResultData` の itemUseCount / deathCount に入れる、音
- [ ] 床の血の跡(11/08)をゲームで確認: 色・量・残る長さ、カメラが動いたときのちらつき、斜面と床の端、空中での出方- [ ] **ステージ1の曲がり角(11/07)をゲームで確認**: 7か所の角を走って通れるか、カメラが回りきるか、角の直後の壁走り(特に角1の先・角3の先・角5の先)の向き、角の外から建物の裏や空が見えないか、角4・角6の見張りを背中から暗殺できるか、スタートから角1までの約170mが長くないか
- [ ] **バトルの三すくみ(11/24 の方向)**: 打ち上げを普段のコンボへ、強(短押し)ではガードを割らない、スキル弱(ガードを割る → Y で山場の一撃)/ スキル強(打ち上げ・アーマーを潰す)、溜め強、雑魚のアーマー攻撃。設計と決めることは `../進捗/バトル_三すくみ_設計メモ.md`。まだ実装していない
- [ ] **Kingmech のトドメ(11/24 に作り直し)を実際に倒して確認**: 闘技場でのカメラ(カメラ①の見上げ・カメラ②の着地の寄り230と止め絵の引き1000。引きは闘技場の壁に近いので、壁が手前に入らないか)、ガトリングが付いているときの割れ方、血殺の文字と割れる所の重なり。着地は End_01(刀は後ろへ振り抜く)で決定。End_02 は試して戻した
- [ ] トドメの作り直しをコミットする(このリポジトリと Unity の `hir4rin/WinterGame2026_ForStageAndModel` の `Assets/Editor/PlayerAnimTool.cs`・`Assets/PlayerAnim/`。どちらもまだ)
- [ ] ガードブレイクのチャンスUIをゲームで確認。チャンスの長さを決める(今は `kChanceTime` 60F×スロー0.2で実時間約5秒。リングもこの長さで減る)、チャンス中の無敵を決める
- [ ] ステージ1の仕上げ(11/06)をゲームで確認: 敵の増え方と谷の8体の戦いやすさ、小物に敵が引っかからないか、血殺の色変えが強すぎないか、スキル演出のカメラで建物の裏が欠けて見えないか
- [ ] **ステージ1(StageType::Cyber)をゲームで確認**: 8mの溝を壁走りで渡れるか(ぬれた通りの先の2連続も)、溝の区画(2枚)と鉄格子の通路(3枚)・ボス前(4枚)で続けて壁走りできるか(落下中に壁走りゾーンの壁へ張り付くようにしたので、ほかの所で意図せず張り付かないかも)、縦穴3か所を壁蹴りで登れるか(広場の出口の縦穴は6m)、10mの飛び降りで困らないか、駅の階段・斜面(約27〜30°)を登れるか、駅の見張りを暗殺できるか、エリア・敵の位置、フレームレート
- [ ] ImGui のウィンドウをゲームの外に出してみる(描画が崩れないか・ゲームが止まらないか・キー入力)。Enemy Debug ウィンドウで攻撃を出して確認
- [ ] ボスの連続攻撃: コードはできた。BossEnemyPirateAttack.csv に1撃目・2撃目の行を書いてゲームで確認(向き・間の長さ・連撃中の被弾で止まってよいか)
- [ ] 追加したボスのアニメ(回避・コンボ)を攻撃CSV・ステートで使う
- [ ] ボスの剣をゲームで確認(握り・向き)。腰の剣(Pirate_Sword_In_Belt)を消すか決める
- [ ] ボスのラウンド切り替えの演出(7→8 のイベント。R0 の死体を消す・変身エフェクト・カメラ)
- [ ] 一時ライト(TempTopLight)を本番のライト調整ができたら消す
- [ ] BossArm: ゲームで付け根のずらしを ImGui で決めて定数に書き写す(今は0＝ボスの腕に重なる)。Anim の Play で腕だけ違うアニメが流れるか確認
- [ ] BossArm Step2: 当たり判定・ステータス行・腕の長さで手の位置を制限、敵のステート(Hit/HitAir/AirStay/AirFall)を腕で通す。本物の腕モデル(骨・アニメ入り)
- [ ] BattleSmoothCamera の戻る条件をゲームで確認(30F / 800 / 100 の調整)
- [ ] BattleSmoothCamera のサイドの決め方をゲームで確認(壁ぎわで逆サイドへ入るか、見えない壁で変わらないか、少しかするだけで変わりすぎないか)
- [ ] 落下禁止をゲームで確認(縁で止まる・辺に沿って滑る・角で止まる・攻撃・回避の後に歩けば落ちる)
- [ ] カメラとステージの当たり判定(案A)をゲームで確認。めり込みが気になれば案B(MV1CollCheck_Sphere の二分探索)へ
- [x] FOVパンチ(ゲームで強さ・長さを確認。場面ごとの強さ・向きは note の8章の表)
- [x] 視野角オフセット(戻すまでずっと)を CameraManager に入れた。今はボス戦で+20°だけ。ゲームで広がり方・20°が広すぎないか確認。ダッシュに使うなら FastRun の Enter/Exit で対にする
- [ ] ブレイクの打ち上げの続き: 敵を打ち上げる処理とCSV(ユーザー)・専用カメラ・演出。ゲームで一連の流れを確認
- [ ] **フェーズ進行の外部化**(遷移表CSV＋グループ指定＋EnterArea)。設計と手順は `../進捗/フェーズ進行_設計メモ.md`
  - [x] Step1 PhaseManagerへ移すだけ(ゲームでの確認はまだ) → [x] Step2 遷移CSV(AllDead) → [x] Step3 デバッグ表示(どちらもゲームでの確認はまだ)
  - [x] Step4 グループ指定/Timer/KillCount(コードは入った。遷移CSVではまだ使っておらず、ゲームでの確認もまだ)
  - [ ] Step5 EnterArea(途中)
    - [x] エリアCSV(`data/Stage/PhaseAreas/Stage003.csv`) → [x] `DataManager::LoadPhaseAreas`
    - [x] SceneMain で読んで `PhaseManager::Init` に渡す → [x] 遷移表のエリア名から `areaIndex` を引く(無ければ assert)
    - [x] `IsInArea` と `IsConditionFulfilled` の EnterArea → [x] 箱のデバッグ描画 → [x] エリアエディタ(ImGui)
    - [ ] ゲームで箱の位置を確認・エディタで直して保存 → [ ] 遷移CSVに EnterArea の行を書いて確認
  - [ ] Step6 イベント・ボス(仮)
- [ ] フォルダ整理後にゲームを起動して確認(特にシェーダー読み込み = 血殺中に敵が黒くなるか)
- [ ] 使われていない定数の掃除(EnemyAttackPre の kAttackPreBlendRate / kAttackPreTrackEndRate、EnemyParry の kAnimEndFrame / kAnimMoveEndFrame)
- [ ] Unityの配置CSVに、1体ごとの上書き用の列(HP・視界など、空欄なら標準値)を必要になったら足す
- [ ] 敵の攻撃データを各Stateで使う(AttackPre → Attack → AttackEnd → 攻撃距離 → 連撃の順)
- [ ] EnemyParry の残り(弾く条件・アニメ・弾き中の被弾の扱い)を決めて実装する
- [ ] PlayerAttackParried の残り(アニメ・必殺技/スキル中・空中で弾かれたとき)
- [ ] ゲームで後隙の長さ(40F)と、最後の姿勢で止まる見た目を確認。止まって見えるなら専用のアニメ(構え直し)を検討
- [ ] ゲームで確認: 敵が倒れるか(地上/叩きつけ/空中)、攻撃が背中側に当たらないか、アニメ速度(二重更新を直した影響)
- [ ] ゲームで攻撃権を確認(敵3〜4体で同時に予備動作に入るのが2体までか、30Fずれるか、中断・死亡で返るか)。デバッグ表示(HasToken / GetUsedCost)を足すと見やすい
- [ ] 攻撃権の待機ステート(EnemyAttackWait)を検討(攻撃距離より外側で周回し、空いたらすぐ攻撃)
- [ ] ゲームで予備動作の長さ・向き固定のタイミング(kAttackPreTrackEndRate)を確認。AttackPre2 も使うか検討
- [x] 実際のUIクラス(HPバーなど)を作って `InGameInit()` に登録する(PlayerHUD。必殺技中などに隠すかはまだ)
- [ ] ゲームを起動して血殺中に敵(本体・取れた腕/頭)が黒くなるか確認
- [ ] ゲームを起動して見た目を確認(血殺の色変えの強さ、血の大きさ(20倍)、向き、白い血、スロー時の速さ)
- [ ] 新しい通常ヒットの血(BloodHit)を実際に敵を斬って確認: 連打で同じ形が目立たないか、敵に重なったときの見え方。よければ血殺・トドメ版を派生させる
- [ ] 確殺・暗殺の血(BloodKill / BloodAssassin)を実際の操作で確認: 空中暗殺、確殺のShort/Long、ボス、霧の丸さ、負荷
- [ ] 多段ヒットで血が出すぎないか確認。多すぎるなら一定フレーム出さない制限を入れる
- [ ] 血殺演出の残り(2D極太斬撃、3Dの白い斬撃、「血殺」の文字、端を黒くするビネット、振動)
  - 描画順の案: 背景(赤) → ステージ(赤フォグ) → キャラ → 2D斬撃 → 3D白斬撃 → 血しぶき → ビネット → 文字
- [x] ステージ用のグラデーションマップシェーダー(11/08 StageColorGrade。フォグは削除)
- [ ] ルートの CLAUDE.md の記載が `2026_summer/` のままなので、`2026_winter/` に直す
- [ ] **列車ステージ(Ch0 0-1)をゲームで確認**(ステージセレクトの3番目「列車ステージ」。StageType::Train)
  - 見た目 `data/Stage/TrainStage/TrainStage.mv1`、当たり判定は箱とスロープだけの `TrainStageCol.mv1`(StageInfo::colModel)。トンネル `data/Stage/TrainTunnel/TrainTunnel.mv1`(13200でループ)を `Stage::DrawTunnel` でカメラの前後6000だけ描き、+Z へ流す(速さ kTunnelScrollSpeed=20/F、y=-150)
  - 編成(前から): 機関車 / 1両目 平台車(オレンジのコンテナ) / 2両目 平台車(さびたコンテナ) / 3両目 通路の車両(中を通る) / 上りスロープ車 / 4両目 通路の車両(扉を閉めて屋根を歩く、屋根y=602、赤いさびの波板) / 下りスロープ車 / 5両目 通路の車両(中を通る) / 6両目 平台車(最後尾)。全長約235m。デモステージと同じくプレイヤーは+Zへ進む(機関車がZ=-7900、最後尾がZ=23400。組み立て後に180°回している)。幅は平台車・通路の車両とも約16m
  - 通路の車両は宇宙船の通路(spaceship_corridor_blend)を横3倍・高さ1.9倍にしたもの(天井・入口は約6m)。トンネルは拡大率11で横だけさらに2倍(幅約44m、天井はデッキから約14.7m、1区間33m。build_all.sh と build_train_stage.py の TUNNEL_SCALE・TUNNEL_X_SCALE をそろえる)。ノードの材質は `prepare_corridor.py` で画像に焼いて `corridor_car.blend` に保存。窓はガラスを外し、外側の壁(縦の部分)と屋根に赤いさびの波板(さびたコンテナのテクスチャから切り出し)を貼ったので、窓からは赤い壁が見える。SF木箱は置いていない。床の切れ目(各車両の前後の端・平台車の左右の縁・スロープの上り口と下り口・屋根の前後の端)には黄黒のテープ(hazard.png、見た目だけ)
  - 座標: デッキ上面 y=0、原点=スタート(1両目の前寄り)。前からの距離u(m) → Z=(u-1.5)*100、X は組み立て時の符号の逆
  - 色: ステージとトンネルは `convert.exe flat` でキャラ・デモステージと同じ「拡散=色×0.1・環境=色×0.9・反射0.1」にしてある(ライトの向きで明るさが変わらず、敵とのなじみがデモステージと同じ)。色は build_train_stage.py の TINT_*、トンネルは build_all.sh の TUNNEL_DIF
  - 敵配置 `Enemies004.csv`・遷移 `PhaseStage004.csv`(A:1両目 → B:2・3両目 → C:4両目の屋根と5両目 → D:6両目 → GameClear)は仮。エリートは今 Swordman
  - 列車の左右の縁(x=±800)と前後の端に、高さ1200の見えない壁を立てて外へ出られないようにしている。連結部のすき間は渡り板(Unity の `Tools > Train Stage > Add Gangway Plates`、何度でも作り直せる)でふさいである。線路の高さの見えない床(当たり判定の Outer、上面 y=-150)は念のため残っている
  - 作り直し: `tools/TrainStage/build_all.sh 素材フォルダ [--corridor]`(Git Bash)。中身は prepare_corridor.py → build_train_stage.py → build_tunnel.py → `tools/FbxToMv1/export_x.py`(.x) → `convert.exe`(mv1)。ゲームのDxLibはFBXを読めないので .x 経由。`preview.exe` でゲームと同じライトの見た目を PNG に、`probe.exe` で当たり判定の高さ・法線を調べられる
  - **Unityで調整する(今後はこちらが本番)**: Unityプロジェクト `Desktop/programm/ninja_motion` の `Assets/Editor/TrainStageTool.cs`。
    `Tools > Train Stage > 1. Import From Game Data (Setup Scene)` で `data/Stage/TrainStage/TrainStage_Unity.fbx`・tex・トンネルを取り込んで `Assets/Scenes/TrainStageScene.unity` を作る(作り直すと調整は消える)。
    `TrainStage`(見た目、車両ごと・コンテナは1個ずつ)と `TrainStage_Collision`(当たり判定、箱1個ずつ・半透明の緑)を動かし・拡大・複製・Cube追加して調整し、
    `Tools > Train Stage > 2. Export To Game (mv1)` で .x → `convert.exe flat` → ゲームの TrainStage.mv1 / TrainStageCol.mv1 を上書き。マテリアルの色・テクスチャ(Assets/TrainStage/Materials)の変更も入る。
    `TrainTunnel_Reference` は目安(EditorOnly、書き出さない)。Unityの座標×100がそのままゲームの座標(+Zへ進む、原点の床はy=0のまま)。
    **build_all.sh を実行すると Unity での調整が上書きされる**。Unity経由の mv1 は Blender 経由と当たり判定・見た目が一致することを確認済み
    手順書は `tools/TrainStage/Unityでの手直し.md`。使った素材は `export_props.py` で Unity の `Assets/TrainStage/Props` にFBX化してあり、`Tools > Train Stage > 3. Setup Props` で `Props/Prefabs` にプレハブ(12個)。
    `Add Collision Box For Selection` で選んだ物の外形の当たり判定を作れる。2. Export は敵配置(EnemySpawns)も Enemies004.csv に書き出す(1. Import で読み込む)
  - Unity の敵配置ツールを直した: `EnemySpawnInitialState.Guard` → `Watch`(ゲームの名前。保存値は同じなのでデモの敵もそのまま)、`EnemySpawnType` に `BossEnemyPirateR1` / `BossEnemyPirateR0` を追加、
    `Tools > Enemy Spawn > Import CSV...`(ゲームのCSVをシーンに読み込む)を追加。デモステージの Enemies003.csv も Unity から書き出し直せるようになった
### 2026-11-18 刀の軌跡(NG4 のヤクモの白い風切り)
- 調査と制作の記録は `../EffectTools/SwordTrail/RESEARCH_NOTES.md`。画像の素材は `../EffectTools/SwordTrail/gen_slash_assets.ps1`。
- **刀身の根元と先を毎フレーム覚えて帯を描く(ソードトレイル)**。Effekseer の弧を置く方式(向きを計算する・CSV の角度で置く)は試して合わなかったのでやめた(経緯は RESEARCH_NOTES)。
- `Character/Player/PlayerSwordTrail.h/.cpp`(vcxproj/filters に登録)。`Player` が `m_swordTrail` で持つ。
  - `Player::Update`: State の前に `SetEmitting(false)`、攻撃の State が CSV の区間の間だけ `SetEmitting(true)`(`PlayerStateAttack::UpdateSlashEffect`)。
  - `Player::Draw`: Update が進んだフレームだけ、刀の位置(`PlayerWeapon::GetBladePos`)を `Sample` で足してから `Draw`。押し戻しの後の位置なので画面の刀と重なる。点の古くなり方はタイムスケール×自分のタイムスケール。
  - 点は `kLife`(8F)で消える。点の間は Catmull-Rom で5分割。区間が切れたら区切りを変えて、前の帯とつながない。
  - 画像は `data/Effect/Slash/Texture/` の `ST_Streaks_d`(線の束。アルファと加算で2回)・`ST_Haze_e`(もや)・`ST_Edge_e`(先のふち、加算)。u は古い側0〜新しい側0.95、v は根元0〜先1。値は .cpp 先頭。
  - DrawPolygon3D で描く。Z は書かない、裏面カリングを切って描いた後に戻す(`Application::Init` で有効)。
- `PlayerWeapon`: `GetBladePos(根元, 先)`(今の手のボーンから計算)・`CalcWeaponMatrix()`。刀のメッシュは拡大されたフレームの下にあるので、先の位置はフレームの行列を掛けて求める(`CalcTipLocal`。katana_blend は +Y に約160)。根元は先の25%(`kBladeBaseRate`)。
- CSV: `ComboChain01.csv` の最後に `slashStart`(軌跡を伸ばし始めるアニメのフレーム)・`slashEnd`(やめるフレーム)。当たり判定の列と同じく ; 区切りで複数、数は同じにする(違うと assert)。空欄なら出さない。列が無くても読める。
  - 最初は1列に「3-9」と書いていたが、**Excel で開くと日付(3月9日)に化ける**ので2列に分けた。CSV の欄に「数-数」「数/数」を書かないこと。
  - 地上弱1〜4・地上強1〜3・切り上げ・空中弱1/4/5 に入れた(空中弱2・3は蹴りなので無し)。空中弱5(回転)は 5-17。
  - 目安は `../tools/SwordSlashProbe/probe.exe` の `fast` の区間(刀の先が速く動いている所)。
- `data/Effect/Slash/SwordSlash.efk`・`SwordSlashSpin.efk`(弧のエフェクト)と `Model/` は今は使っていない(読み込みもしていない)。
- 確認: Debug・Release のビルドは通った。一時コードで攻撃を順番に出して3Fおきに撮り、刀に沿って軌跡が伸びて縮んで消えること、空中弱5を空中で出すと回った通りに出ることを確認した(一時コードは消した。画像は `../EffectTools/SwordTrail/game_shots/trail2_sheet_*.png`・`trail_spin_2.png`)。
  空中弱5は地上で出すとすぐ着地するので軌跡がほぼ出ない。**実際に操作しての確認・ヒットストップやスロー中の見え方はまだ**。
### 2026-11-18 ヒットの風のエフェクト(HitWind・NG4 の Y長押しの絶技を参考に)
- 参考: YouTube「ヤクモの技構成紹介｜全武器」の Final Charge(2:46〜3:07)をコマ送りで見た。ヒットの作り = 0〜2F 放射状の白い光とブラー → 3F〜 煙っぽい半透明の弧(中に細い筋)が敵を巻いて広がる(〜0.2秒) → 細い名残が0.5秒ほど。色は白〜薄い青灰色だけ。
- 決定: **通常・強・溜めでヒットを分けない**(全部この強い版)。スキル技は色・光る粒・地面の輪・長く残る、でヒットと分ける。
- `data/Effect/Hit/HitWind.efk`(テクスチャは `Hit/Texture/HW_*`)。BloodHit と同じ大きさの基準(Dummy=幅3・高さ9。`kBloodSplashScale` の20倍)。
- ゲーム: `AsyncData::HitWindEffect`(System で読み込み・解放)。`EnemyBase::PlayBloodSplash` で血と同じ位置・向き(+Z=プレイヤー→敵)に再生。**必殺技中は出さない**(ボスも PlayBloodSplash 経由なので出る)。
- 確認: Release のビルドは通った。一時コードで `-bench` のステージ1、プレイヤーの前に風と血を出して3Fおきに撮った(一時コードは消した。画像は `../EffectTools/HitWind/game_sheet_v1.png`・`game_crop_v1.png`)。3Fで放射の線、6〜15Fで弧が巻いて消える。
- 作業ファイル `../EffectTools/HitWind/HitWind_v1/HitWind.efkefc`(Dummy 入り。書き出す前に Dummy を消して、書き出したら元に戻す)。テクスチャは `../EffectTools/HitWind/gen_hitwind_textures.ps1 出力先 接尾辞`。
  - ノード: Arc(Ring の三日月5枚。開始/終了角をイージングで動かして弧が走る・HW_Arc_b)、Wisp(名残の大きな弧2枚・HW_Wisp_b)、Flash(加算の光4F)、Haze(画面を覆う薄い青白5F)、Rays(引っかいた線70本・2〜5F・HW_Ray_c)、Smoke(薄い煙7個)。
- Effekseer MCP の注意: node_xml_set でテクスチャを相対パス(`Texture/x.png`)で入れると、撮影・自動保存で UriFormatException になりエディタが落ちる。テクスチャは param_set で絶対パスを入れる。
- まだ: ゲームで敵を斬っての見え方(血と重ねたとき・連打で多すぎないか・重さ)。NG4 の暗転・画面のズームブラーはエフェクトだけでは出せないので、やるならゲーム側。
### 2026-11-19 スキル攻撃が当たったときの風(SkillHit・赤黒に決定)
- 通常のヒット(HitWind・白)と分けるため、スキルは色付き・量が多い・長く残る。HitWind を元に、弧を8枚(暗い色)＋光る弧6枚(加算)、衝撃の輪(Shock)、飛び散る光の粒50個(Sparks)、名残3枚(〜60F)、画面を色で暗くする Haze(10F)。
- 赤黒と青白を作ってゲームで比べ、**赤黒に決めた**(青白はゲームから外した)。
- (追記 v2) 「もっと通常ヒットのように風っぽく・風の量を多めに」→ 作業ファイル `SkillHitRed_v2.efkefc`(今の SkillHit.efk はこれ)。衝撃の輪(Shock)を消し、粒を18個に減らした。風の弧を白に近い色(240,214,218)で14枚＋外側の大きな弧 ArcOuter 8枚(HW_Arc2_b・4Fから・〜30F)＋赤く光る弧10枚(加算)、名残6枚。赤は光る弧・放射の線・粒・画面の暗い赤だけ。比較の画像 `../EffectTools/HitWind/game_normal_vs_skill_v2.png`(上が通常・下がスキル)。
- `data/Effect/Hit/SkillHit.efk`(テクスチャは HitWind と共通＋`SH_Ring_a`)。作業ファイル `../EffectTools/HitWind/SkillHit_v1/SkillHitRed.efkefc`(Dummy 入り。書き出し先の名前は SkillHit.efk)。青白の作業ファイル `SkillHitBlue.efkefc` も残してある(ノード構成は同じで色だけ違う)。
- ゲーム: `AsyncData::SkillHitEffect`。`EnemyBase::PlayBloodSplash` で `m_attackData.attackType` が `SkillAttack`・`ImpactSkillAttack` なら HitWind の代わりに出す。
  - Kingmech の `CutGatling` は `m_attackData` を入れずに PlayBloodSplash を呼ぶので、前の攻撃の種類で決まる(ずれる可能性あり)。
- 確認: Release のビルドは通った。一時コードでステージ1に赤黒→青白の順に出して撮った(一時コードは消した。`../EffectTools/HitWind/game_skillhit_red_blue.png`)。**実際にスキルで敵を斬っての確認はまだ**。
- (追記 11/19)**スキル血殺では風(HitWind / SkillHit)を出さない**(ユーザーの指示)。`EnemyBase::PlayBloodSplash` で、`Player::GetIsUltimating()`(必殺技状態)かつ スキル1・空中スキル1・スキル2・スキル3の着地(`AttackCol` の血殺の条件と同じ)なら出さない。
  血殺になるスキルの全部の当たり(最後の一撃の前も)で消える。血(BloodHit)はそのまま。Release のビルドは通った。**ゲームで実際にスキル血殺を出しての確認はまだ**。
### 2026-11-19 列車ステージのライティング(TrainLighting・NG4 の列車を参考に)
- 参考: YouTube「NINJA GAIDEN 4 - Normal - Tutorial」(列車の場面は0:20〜6:40)。全体はかなり暗い紺〜黒、トンネルの輪に水色の管の光が並んで流れ、近くを通ると床とキャラが青く染まる。床の縁・キャラの横は橙。車内は橙の環境光と赤い縦の灯。遠くは黒に沈む。
- 決定(会話で): しっかり暗く / トンネルの天井灯とリングに明かりを置いて一緒に流す / 通路の車両の中は暖色にしてトンネルの明かりを入れない。
- `Stage/TrainLighting.h/.cpp`(vcxproj/filters に登録)。`Stage` がトンネルのあるときだけ作る(`GameInit` の最後)。`SceneMain` は `m_stage->UpdateLights(プレイヤーの位置)`(CSV の明かり＋これ)・`DrawLightDebugWindow()` を呼ぶ。値は .cpp 先頭。
  - **流れる明かり**: トンネル1本(13200)の区間(3300)ごとに、真ん中にリング照明(水色・強い・届く距離1300)、前後833に天井灯(水色がかった白・弱い)。`Stage::DrawTunnel` と同じ位置の計算でトンネルと一緒に流す。
    プレイヤーから **2500** 以内の近い順に最大16灯(車内の明かりと合わせて)、遠い端800でフェード。リングの光の帯が床を後ろへ流れていく。
  - トンネルの発光の色を変えた(`MV1SetMaterialEmiColor`。白い天井灯 → 水色がかった白、黄色いリング → 水色)。mv1 は変えていない。
  - **車内**: 通路の車両3両(z 4250〜8296 / 10697〜14744 / 17144〜21190、x±780、y-40〜590)を「車内の箱」にして、箱の中はトンネルの明かりを使わず、橙の明かり(各車両に1000おき)だけ。屋根の上(y602)は外。
  - **空気感**: `ModelShaderManager::SetAtmosphere`(`LitModelPS.hlsl` の b10)。いつもの光の環境光(=マテリアルの明るさ)に、上向きの面は紺・下向きは暗い紺・平行光(ほぼ上から青)・横から橙(+X、車内では無し)を掛ける。車内の箱の中は橙。ステージ・敵・扉に効く。
  - **プレイヤー**: `CharacterLook::Settings()` を列車用(上から青、環境光は紺、ふちの光は橙)にし、車内に入ると10F少しで橙に切り替える。ステージを出るとき(`~TrainLighting`)に元の設定に戻す。
  - フォグ: 色 8,8,8 → 紺に近い黒(3,5,12)、始まり 2000 → 1500。
- シェーダー: 明かりの計算を `Render/Shader/StageLight.hlsli`(b4・`IsIndoor`・`CalcStageLights`)にまとめ、`LitModelPS` と `CharacterLookPS` から include。
  明かりごとに照らす場所を選べる(`ModelShaderManager::LightArea`: Any / OutdoorOnly / IndoorOnly。シェーダーには距離の2乗・1/距離の符号で渡す)。車内の箱は `SetIndoorBoxes`(最大4つ)。ステージ1(CSV の明かり)は Any・箱0個なので今まで通り。
  **hlsli も BOM なし**で保存すること。
- F2 の「Train Lighting」(Debug): 明かりのオン・オフ、天井灯・リング・車内の強さ、空気感の色。
- 重さ(Release・`-bench=900 -stage=2 -pace=none`・スタート地点、2回ずつ): 1フレーム 0.47 → 0.56ms(+0.09ms。60fps の 0.5%)。
  - 内訳(一時コードで部分ごとに切った): 増えたのは全部 GPU(Flip が伸びる。CPU の Draw:Stage は同じ)。スタート地点の明かりは6灯(リング2・天井灯4)で、**1灯あたり約0.013ms**(天井灯なしで 0.51ms)。車内の箱の判定 約0.02ms、空気感(b10)はほぼ0。
  - トンネルだけ車内の箱・車内の明かりを省くのは効かなかった(0.56ms のまま)。
  - 天井灯の明かりを外すと 0.563 → 0.514ms で絵もほぼ同じだった(`../tools/TrainStage/lighting/lamp_on_off.png`)が、**ユーザーの判断で天井灯の明かりは残した**。
  - **明かりを使う距離を 3600 → 2500 にした**: 列車の上の位置ごとの灯の数(流れるので平均/最大)は 3600 で 6〜12灯 → 2500 で 4〜9灯(約3割減)。スタート地点の1フレームは 0.562 → 0.539ms(3回の平均。6灯 → 4灯)。灯の多い車両のあたりはもっと減るはず(そこでは測っていない)。
    同じカメラの絵は一番大きい差 10/255 で見分けられない(`dist_3600_2500.png`、上が3600・下が2500)。
- 確認: Debug・Release のビルドは通った。4ステージとも `-bench=200` で最後まで動いた。一時コード(決めたカメラで撮る)で前後を撮って比べた(一時コードは消した。`../tools/TrainStage/lighting/before.png`・`after.png`、同じカメラで6Fおきに撮ってリングの光が流れるのを見た `after_flow.png`。after の2枚は今の設定(天井灯あり・距離2500))。
  **実際に遊んでの確認はまだ**(戦っているときの見やすさ、白い敵がリングの光の下で明るすぎないか、車両の出入りでのプレイヤーの光の切り替わり)。床の白い格子の線はデバッグの `DrawGrid`。
### 2026-11-19 列車ステージの車輪の火花(TrainSparks・NG4 の列車を参考に)
- 参考: NG4 チュートリアルの動画(0:40 あたり)。車体の横の床の高さから、橙〜黄の短い火の粉が後ろ上へ飛び、出る所が橙に光る。
- 決定(会話で): 作るのは**車輪の火花(橙)だけ**(青白い電光・流れる光の筋は今回は作っていない)。置き方は**列車の決まった場所**(各車両の前後の台車の左右)。
- エフェクト: `data/Effect/Train/TrainSpark.efk`(右用、+X へ飛ぶ)・`TrainSparkL.efk`(左用、-X へ飛ぶ)、テクスチャ `Texture/TS_Glow.png`。1/20 で作成。
  作業ファイルは `../EffectTools/TrainSpark/TrainSpark_v1/TrainSpark.efkefc`・`TrainSparkL.efkefc`(**左右は X の速さの符号だけ違う。片方を直したらもう片方も同じに直して両方書き出す**)。
  - ノード: Glow(出る所の橙の光 14F)、Sparks(70個、移動方向ビルボードの細長い光、+Z(後ろ)へ 0.35〜1.1/F・上へ、重力)、Embers(22個、ゆっくり落ちる火の粉)。約30Fで消える。
  - **マイナスの大きさ(SetScale の X を負)で左右反転すると、ビルボードが壊れるので使わない**(最初そうして画面がおかしくなったので2つに分けた)。
- `Stage/TrainSparks.h/.cpp`(vcxproj/filters に登録)。`Stage` がトンネルのあるときだけ作り、`Stage::UpdateLights` で毎フレーム呼ぶ。エフェクトは自分で読み・消す(System の AsyncData には入れていない)。値は .cpp 先頭。
  - 発生点: 車両9つ(機関車も)の前後の台車(端から350)× 左右 = 36か所。位置は車体の横(±800)のすぐ外 x=±825、y=-75(内側だと車体に隠れて見えなかった)。
  - 各点が 40〜160F のランダムな間隔(タイムスケールで進む)で、プレイヤーから3000以内なら出す。大きさは45倍(20倍だと小さかった)。シーンの終わりに再生中のものを止める。
  - 重さ: Draw:Effect 0.01〜0.02ms、1フレーム全体は変わらない(Release・待ちなし約0.52ms)。
- 確認: Release のビルドは通った。4ステージとも `-bench` で最後まで動いた。一時コード(決めたカメラで撮る・火花を多めに出す)で車体の横から撮った(一時コードは消した。`../EffectTools/TrainSpark/game_spark.png`・`game_spark_left.png`、エディタの絵 `editor_timeline.png`)。**実際に遊んでの確認はまだ**(出る頻度・大きさ、プレイヤーの後ろからのカメラでの見え方)。
- 気づいたこと(前から・未対応): 列車の横の外側(x が ±1100 より外)から +Z を見ると、トンネルの遠く(カメラのファー5000の先)が**白く**見える。ライティングを切っても出るので今回の変更ではない。遊ぶ範囲(x ±800)のカメラで出るかは見ていない。

### 2026-11-19 落下死の条件(リスポーンはまだ)
- 壁ゾーンに種類 `DeathZone` を足した(`Collider::ColRole::DeathZone`、CSV の type も `DeathZone`)。壁ゾーンのエディタで選べる。線は赤。押し戻しはしない(`CollisionManager::IsWallZone` に入れた)。
- `Stage::GetKillY()`: 当たり判定のモデルの一番下 − 500(`kKillYMargin`)。`GameInit` で参照メッシュから求める。テスト -600 / デモ -1800 / 列車 -670 / ステージ1 -1900(一時コードで確認)。タイトルのステージは -1e9(落ちない)。
- `Player::CheckFallDeath()`(`Player::Update` の速度を0にした直後): DeathZone に入った か `GetKillY` より下 なら `m_deathCause = Fall`・`m_isDead = true`。そのあと `Update` はそこで return(その場で止まる)。HP が0のときは `m_deathCause = Hp`(PlayerStateDie は今まで通り)。`GetDeathCause()`。
- **死んだあとは何も起きない**。リスポーンはユーザーが実装する。手順は `../進捗/note_リスポーンの実装手順.md`(落下 → 最後に安全に着地した場所、HP0 → フェーズのチェックポイント＋フェーズのやり直し)。進行方向の案内の点とは別のデータにする(会話で決めた)。
- Debug(x64)でビルドは通った。4ステージとも `-bench=60` で正常終了。**DeathZone を置いて入る確認・落ちる確認はまだ**。
- (追記)**列車とステージ1の下に DeathZone の板を1枚ずつ敷いた**(すり抜けたとき用。落ちない作りなので普段は入らない)。名前は `Death_Floor`。
  - 当たり判定のモデルの範囲(一時コードで測った)の一番下から 100 下を上の面、厚さ 400(下の面 = `GetKillY`)、横は範囲より 3000 ずつ広い。
  - 列車 `Stage004.csv`: 中心 (0, -470, 7834)・半分の大きさ (4117, 200, 18757)。範囲は x ±1117 / y -170〜1200 / z -7922〜23591。
  - ステージ1 `Stage005.csv`: 中心 (5555, -1700, 22645)・半分の大きさ (12345, 200, 26295)。範囲は x -3790〜14900 / y -1400〜4400 / z -650〜45940。
  - 一時コードで、スタート地点ではゾーンの外、板の中(落下死の高さ +200)に移すと落下死になることを両方で確認した。ステージを作り直して範囲が変わったら直すこと。

### 2026-11-19 列車ステージのエンディング(トンネルを抜ける → クレジット → ロゴ。NG4 の Ch0 8:30〜を参考に)
- 参考: YouTube の NG4 のプレイ動画(vz9_ruDj4JI)の 8:30〜9:18。歩いて出口を抜ける → 青い霧 → カメラが低く寄って見上げる → 霧が晴れる → 引いて歩ける → 赤いクレジット3枚 → タイトルロゴ。抜けた先に見せる景色は 11/21 に足した(下の欄)。
- きっかけ: 遷移表の最後の行の event を `Ending` にする(`PhaseStage004.csv` の `6,AllDead,F,-1,Ending`)。`PhaseEvent::Ending` のときは `SetIsBattleEnd` を立てず `PhaseManager::TakeEndingRequest()` を出す。SceneMain が `TunnelEnding` を作り、ロゴが終わったら `SetIsBattleEnd` → いつもの暗転でリザルト。トンネルの無いステージで Ending を使うとすぐリザルト。
- **確認用: F7 か起動の引数 `-ending`**(敵を消し、`PhaseManager::DebugFinish()` でフェーズを止めてすぐ始める)。例 `2026_winter.exe -bench=2400 -stage=2 -ending`。スキップは無い。全体で約36秒。
- `Stage/TunnelEnding.h/.cpp`(進行役。値は .cpp 先頭): Wait(90F、血殺・演出中は数えない)→ Approach → WhiteOut(100F)→ Clear(240F)→ Gaze(200F)→ Credit → Logo → Done。時間は実フレーム。
  - Approach: `Stage::StartTunnelExit` で 2500 より先のトンネルの継ぎ目を出口にし、それより先のトンネルは描かない。継ぎ目は 13200 おきなので、遠いときは列車を速くして約300Fで着くようにする(`SetTunnelSpeedScale`)。
  - トンネルの中は背景を黒いままにする(トンネルのモデルは天井が続いていないので、背景を明るくすると頭の上が空に見える)。代わりに出口の位置にアーチ形の光(`Stage::DrawTunnelExitLight`)を**ステージより先に・Zを使わずに**描く(出口より先の列車も上に重なって見える)。大きさはトンネルのモデルの範囲から測る。
  - 抜けたら背景を白に、フォグを 0〜700 の白い霧に。30F後にプレイヤーを止め(`SetIsEventPlaying` + `ForceIdleState`)、`EndingCamera` で低い所から見上げる。Clear で霧を晴らして空の色(背景・フォグとも暗い青)に。
  - Gaze の後にカメラを引いて歩けるようにし、クレジット(1枚 216F + 間 42F)× 3 → ロゴ 366F。
  - 背景の色は `SetBackgroundColor`。`TunnelEnding` のデストラクタで黒に戻す。フォグは `Stage::SetFogOverride`(列車のフォグの代わりに使う)。
- `Camera/CameraState/EndingCamera`(`Type` 25): プレイヤーの足元から「後ろの距離・高さ・注視点の前の距離・高さ・視野角」(`Shot`)で置き、`MoveTo(shot, frame)` で次の置き方へなめらかに動く。`SetForward` で移動の入力の基準の向きも決まる。**ステージとの当たり判定はしない**(後ろのコンテナに当たってカメラが前へ飛んでいた)。
- `UI/EndingUI`(Front): `BattleManager::EndingScreen` を見て描く。エンディング中は HUD を消す(`PlayerHUD`)。
  - クレジット: Times New Roman の赤い文字。赤い四角のノイズ → 少し大きい X がちらつく → 左から順に本当の文字に変わる → 約3.3秒 → 赤い四角で消える。色ずれ・横のにじみ・走査線つき。中身は仮(`DrawCredit` の表)。
  - ロゴ: タイトルの画像(`data/UI/Title/`)を使う。赤い忍が左から出る → 赤がまだらに抜けて鋼に → 斬り口の光 → 完成形がまだらに出る・血のしずく → 約4.7秒 → 赤くなって横にぶれ、まだらに消える → 後ろの筆だけ赤く少し残る。
  - まだらに出す・消すのは `SetBlendGraphParam(..., DX_BLENDGRAPHTYPE_WIPE, ...)`。ブレンド画像(まだら・左からのワイプ)は Init で SoftImage に作る。`DrawRotaGraphF` でも効く。
- 気づいたこと: `SetUseBackCulling(true)` が全体で入っているので、`DrawTriangle3D` などは向きによって描かれない。トンネルのモデルの範囲は z ±約6700(置いた位置が真ん中)。
- 確認: Debug・Release のビルドは通った。Release の `-ending` で15Fごとに画面を撮って(一時コード・消した)、出口の光が近づく・白い霧・見上げ・霧が晴れる・クレジット・ロゴ・リザルトまで流れることを見た。**実際に最後のフェーズを倒しての確認はまだ**。プレイヤーを動かしたときのカメラ・抜けた後のトンネルの明かり(TrainLighting)の見え方もまだ見ていない。

### 2026-11-21 列車ステージのエンディング: トンネルを抜けた後の景色(ステージ1の夜の街＋線路脇の灯り)
- 決定(会話で): 抜けた先は**ステージ1の夜の街へ向かう**景色。細かい物は**線路脇を流れる柱・灯り**だけ(坑口・雨・月は入れていない)。
- `Stage/TrainOutside.h/.cpp`(vcxproj/filters に登録。値は .cpp 先頭)。`Stage` がトンネルのあるときだけ作る。
  - 空: ステージ1の `SkyBox`(`data/Stage/CyberStage/Sky`、紫の夜空と遠くのビル)。`Stage::Draw` の最初(出口の光の前)に、割合(`SetRate`)のアルファで描く。
  - 遠くの街の光の粒: 空の絵(front/back/right/left)の行 220〜640 から「3ピクセル離れた4点より 50 明るい点」(窓)を拾い、1面140点をカメラから 4300 の向きに置く。色は窓の色を明るくしたもの、瞬きつき。空と同じ割合で出す。
  - 線路脇の灯り: `data/Stage/TrainTrackside/TrackLamp.mv1`(Cyberpunk Megapolis の `CP_Street_Lamp_03`、2倍)を出口から 600 先から 1300 おきに左右交互、x ±1500、根元はレールの高さ(-150)、腕を線路の方へ。出口と一緒に流れる(`m_tunnelExitZ` から測る)。頭に橙の光の粒。
- 書き出し: Unity の `ninja_motion/Assets/Editor/TrackPropTool.cs`(新規)。`-batchmode -executeMethod TrackPropTool.Export` で LOD0 を焼いて `CyberStageTool.WriteX` → `convert.exe flat`(列車ステージと同じ)。テクスチャは `CP_Traffic_Light_A_lit.png`(頭の光が焼いてある)。`TrackPropTool.Survey` は候補(街灯3種・ポール・電柱)を `Library/TrackPropShots/` に撮る。
- `TrainLighting`: `SetTunnelExit` で**出口より先のトンネルの明かりを使わない**(前は抜けた後も水色の明かりが流れていた)。`SetTrackLamps` で灯りの頭を明かり(`Kind::Track`、橙がかった白・強さ1.8・届く距離1500、外だけ)にする。通ると床・コンテナ・キャラが橙に照らされる。ImGui に「Track」。`SetOutsideRate` で空気感(上・下・平行光)とキャラの空の色を紫の夜に寄せる。
- `TunnelEnding`: Clear(霧が晴れる)の間 `Stage::SetOutsideRate(t)`、その後は1。晴れた後の背景・フォグはステージ1の空の地平線の色 (48,21,54)、フォグ 1500〜4950(前は暗い青・6500 で、ファー5000で切れていた)。
- 確認: Release の `-ending` で20Fごとに撮って(一時コード・消した)、出口から柱が見える → 白い霧の中に灯り → 霧が晴れて紫の街 → 灯りが左右を流れる → クレジット・ロゴの後ろにも街、を見た。Release・Debug のビルドは通った。**実際に最後のフェーズを倒しての確認・プレイヤーを動かして横を見たときの見え方(柱の根元が浮いて見えないか・下が暗い空のままでよいか)はまだ**。
- 気づいたこと(前から・未対応): Release で画面の真ん中に緑の縦線が出ている(エンディングの前から。空を描くと隠れる)。何の線かは調べていない。

### 2026-11-22 チュートリアルのステージを作り直した(一本道 → ぐるっと回る形)
- ユーザーの指摘: ところどころ隙間がある・最初の暗殺の場所が広すぎる・まっすぐ進みすぎ。教える順番(①壁キック → ②壁走り → ③暗殺 → ④連続壁走り・空中暗殺 → ⑤戦闘 → ⑥長い縦穴)はそのまま。
- 原因: 全区画が x≈0 の上に z-6〜184 で一直線(倉庫から次の壁走りと最後の縦穴まで見えていた)。倉庫は 28×24m に見張り1体。囲いをプレハブ(`Factory2Wall`・屋根2枚)で作っていて継ぎ目・窓・屋根の真ん中から空が見えた。壁走りの壁(厚さ0.6m)の下に床が無く、下が抜けていた。
- 形(m、+Z が北、約70m四方): ①操車場(原点、y0、14×16m、高さ10mの擁壁)→ 北の縦穴を壁キック → 荷揚げ場(y5)で**東へ** → ②溝を北の壁で壁走り → 踊り場から**北へ**物陰の通路 → ③倉庫の小部屋(10×12m・天井5.5m、通路を抜けると見張りの真後ろ5m)→ 西の壁のシャッター(T1 を倒すと開く)から**西へ**街 → ④連続壁走り → ⑤中庭(y1、16×16m)で空中暗殺・3体 → 南の塔のシャッター(T3 を倒すと開く)→ ⑥縦穴(y1〜31)→ 屋上。塔はループの真ん中寄りで、どこからでも見える目印。ループの内側は平屋の工場(`T91_Inner`)でふさいだ。
- Unity `TutorialStageTool.cs`(作り直し。前の版は `ninja_motion/Backup/TutorialStageTool_before_1122.cs.txt`、シーンは `Backup/TutorialStageScene_before_1122.unity`、ゲームの前のデータは `Backup/tutorial_game_data_before_1122/`):
  - 区画はまっすぐ(+Z へ進む・-X が左手)の座標で書き、`Frame`(入口の位置と向き)と `InFrame` で回して置く(作る前と後のシーンの Transform を比べ、新しくできた一番上の物だけを回す。区画の親は `Section` で先に作っておく)。壁走りの壁(`RunWall`)・溝の縁・斜面が Z 向きしか作れないため。90度ずつなので書き出しの箱(ゾーン・エリア)はそのまま正しい。
  - `FWorld`(①・荷揚げ場)/ `FDockRun`(12,20, 東)/ `FWarehouse`(31.5,29, 北)/ `FNeon`(25.5,45.5, 西。街と中庭)/ `FShaft`(-18.5,37.5, 南。塔と屋上)。
  - まわりの壁は全部 `Shell`(見た目と当たり判定の箱、`CP_Concrete_01` を区画ごとに工業の素材へ差し替え)。プレハブは飾りだけ。壁の上には高さ24mまで見えない壁。
  - 遠景: 地面 ±500m(y-3.2)と超高層ビル18本の輪(半径110〜150m、`T92_Skyline`)。屋上・縦穴の上から何も無い所が見えたため。
  - **隙間のチェック `Tools > Tutorial Stage > 4. Check Gaps`**(`BuildAndShots` でも流れる): 種・空中の位置から目の高さで8方向を撮り(空は背景色・フォグなし)、地平線より下に背景色が見えた向きを `Library/TutorialStageGaps/report.csv` と画像に出す。今は屋上と縦穴の一番上で、ビルの間の地平線ぎわ(地面の端)だけが残る。
  - バッチ: `BuildAndShots`(作る・撮る・隙間)→ `OpenBakeExport`(見えない面を調べ直して書き出す)。`OpenShotsGaps` もある。
  - 書き出し: 見た目 39759 三角形(見えない面を 19602 省いた)、当たり判定 1176、壁ゾーン5・エリア3・明かり17・敵5。
- 扉: `GateAssetTool` の書き出しを `ExportGates(表, フォルダ, CSV名)` に分け、`ExportTutorialGates` を足した(`data/Stage/Gates/Stage006.csv`・`Gates/Tutorial/`)。区画の色は `TutorialStageTool.ZoneOf`(`SectionZoneOverride`)。
  - `TutRoomExit`(2630,500,4550、向き-90、幅3m・高さ4m、フェーズ0〜1 で閉)、`TutShaft`(-1850,100,3730、向き180、幅2.5m、0〜3 で閉)。
  - **シャッターの部品は表(向き0で -Z 側)からしか見えない**ので、プレイヤーが来る側に表を向ける(最初は 90 / 0 にして、部屋・中庭から見ると透けていた)。
- ゲームのコードは変えていない(開始は原点で +Z 向きのまま、`Kick_Long`・`Area_*`・遷移表 `PhaseStage006.csv` の名前も同じ)。
- (追記)**ドアの下の穴を埋めた**: 倉庫の裏口は壁の厚さ1m(x2550〜2650)の中にあり、部屋の床(x2650〜)と街の床(〜x2550)の間に床が無く、シャッターの前後に溝が見えていた。`TutorialStageTool.DoorwayFloor`(台と床)を足した。シーンへは建物の列を選び直さないよう `AddDoorwayFloorToScene`(バッチ、2回呼ばない。印は `DoorwayPlinth`)で足して書き出した。塔の縦穴の扉は床がつながっていて穴は無い。
- (追記)**最後の自動壁キックのカメラが物に重ならないようにした**(`TutorialFinale`): 前は「登り始めたときにカメラがいる側」へ縦穴の端から最大 29.5m 引いていて、(1) 中庭は奥行き16mしかないので中庭の向こうの建物の中に入る、(2) カメラが屋上側にいると塔・屋上の中に入る、の2つが起きていた。
  - `CalcPullLimit`: 縦穴の端から引きたい所まで、足元+5m〜縦穴の上+7mの高さで2mおきに横に線を当て(`Stage::CollCheckCameraLine`、当たり判定のモデル・扉)、一番手前の当たりの2m手前までにする。足元+5mから上だけ調べるのは中庭のコンテナに当てないため。
  - 両側を測って、引ける距離が3m以上違えば広い側から見る(同じくらいなら今までどおりカメラがいる側)。今のステージでは中庭側、引く距離は約18.5m(中庭の右の見えない壁 z5400 の手前)。値は `TutorialFinale.cpp` の先頭(`kPullCheckLow` / `kPullCheckStep` / `kPullWallMargin` / `kPullSideDiff`)。
  - 確認: 一時コードでわざとカメラを屋上側にして縦穴に入れ、壁キックの入力を流して20Fおきに撮った(一時コードは消した)。直す前は屋上の床が映って塔の中から見ていた。直した後は中庭側から、縦穴が真ん中のまま上へ遠ざかり、建物に入らない。扉の下も前後を撮って確かめた。**実際に操作しての確認はまだ**。
- 確認: Release(x64、出力は一時フォルダ)でビルド。一時コードで `-bench=900 -stage=4` の各区画にプレイヤーを置いて撮った(一時コードは消した): 操車場から縦穴、荷揚げ場から東の壁走り、通路の先に背中を向けた見張り、部屋の裏口のシャッター(閉)、街の連続壁走り、中庭、塔の縦穴とシャッター(閉)。**実際に操作しての確認はまだ**(壁キック・壁走りで渡れるか、通路から見張りに気づかれずに近づけるか、空中暗殺の位置、扉が開くか、登場演出のカメラが擁壁に当たらないか、屋上からの見え方)。

### 2026-11-22 チュートリアルの登場演出をステージ1と同じ形に(C1・屋上なし、約4.3秒)
- 流れ: 空から斜めに落ちてくる(列車から落ちた続き。`TrainFallTrail` を足元に付ける) → 着地点の真上で空中強攻撃を振りかぶる → 突き下ろし → 着地 → 回り込んで背中へ。C4 以降はステージ1と同じ。
- `PlayerStartMovieFrame` に `Kind`(Roof=ステージ1 / Fall=チュートリアル)。Fall の値は `kFallCut2Frame`(70、フェードインを含む)・`kFallCut3Frame`(30)・`kFallStartSide/Height`(-350, 2200)・`kFallApexHeight`(1400)。種類で変わるものは `ApexFrame()` / `LandFrame()` / `TotalFrame()` / `ApexPos()`。
- カメラ: `PlayerStartMovieCutCamera::BuildCuts` で Fall のときは C2(落ちながら顔のアップ、Follow::All)→ C3(正面の少し下に固定)→ C4 → C5。C4・C5 は共通。
- プレイヤー: `PlayerStateStartMovie` に `Phase::Fall`(FallStartPos → ApexPos へまっすぐ)。**モーションは最初から空中強攻撃**(ユーザーの指示。Enter で `AirHeavyAttack1` のアニメにして止めるフレームで構えたまま落ちる)。Leap の振りかぶりは `StartAttackAnim`(真上に着く10F前)。煙の尾は着地で止め、Exit でエフェクトを消す。
- ニア: 標準は `SceneMain::Init` の 100 で、C2 の寄り(顔まで約150)で手前の腕・刀が切れていた。`PlayerStartMovieCutCamera` の Enter でニアを 10(ほかの演出カメラと同じ)、Exit で 100 / ファー 5000(SceneMain と同じ値)に戻す。ステージ1の C1〜C5 にも効く。
- (追記)**登場演出のカメラ3つをユーザーの書き方に寄せた**: Land / Turn の `CalcGoal` → `FixCameraPos()` の override。Enter は「data を pos / target / goal に入れて `ResetBlend`」の形(Turn の角度は前と同じく着地点の正面から)。3つとも Exit でカメラ→注視点の向きから `m_angleH/V` を出し直す、空の `CameraSetting()`、ヘッダーは `/// <summary>`。動きは変えていない(`-stage=3`・`-stage=4` で撮って確かめた)。
  寄せていない所: Cut の表持ち・`ApplyCut` の直接代入、実フレームで数える(プレイヤーの演出と合わせている)、着地点からの相対の位置、ニアを Exit で戻すこと。
  - 気づいたこと: ユーザーの演出カメラ(暗殺・血殺・必殺技・部位破壊)は Enter でニアを 10 にして戻していないので、一度使うと以後ずっと 10 のままのはず(未確認)。
- `SceneMain::StartPlayerStartMovie(kind)`(Cyber は Roof、Tutorial は Fall)。`PlayerStateDropIn`・`StartPlayerDropIn`・`Player::StartDropIn` は消した(vcxproj/filters からも)。`PlayerStartMovieLandCamera` の `delayFrame` は今は使っていない。
- 確認: Release(x64)でビルドが通った。一時コードで `-bench=420 -stage=4` の画面を6Fおきに撮り、全部の流れがつながることを見た(一時コードは消した)。**カット割りは仮**: C2 は顔が右に寄って近すぎる、C3 はプレイヤーが小さい。ImGui での調整はユーザーがする。ステージ1の登場は値を変えていないが、通しで撮り直してはいない。

### 2026-11-21 タイトルコールの後にミサイルに囲まれ、爆風から飛び出して落ちる → リザルト → チュートリアル
- 原作(NG4 Ch0)は、東京が見えたところで D.D.O. の兵が来て列車から飛び降りるしかなくなる。ここでは**ロゴの後に少し歩ける → 飛び降りる場所に近づく(か8秒たつ)とミサイルに囲まれる → 最後の大きな爆発の中から列車の外へ飛び出して落ちる → 落ちている途中で暗転してリザルト**。全部ゲームの中の演出(動画ではない)。
  - 最初は「A で自分から飛び降りる/待つとミサイル1発で自動」だったが、カメラのカットと突然来るのが微妙と言われて作り直した。
- 流れ(`TunnelEnding`、値は .cpp 先頭。フレームは実フレーム):
  - ~~`Escape`(ロゴの後に歩いて飛び降りる場所を探す)~~ → **11/22 に消した(下の欄)**。ロゴが消えたらすぐ `StartAmbush`。
  - `StartAmbush`: 操作を止める、`FindJumpEdge` で跳ぶ向きを決める(足元から左右へ縦の線を引いて床が切れる所。胸の高さで物にぶつかる側は避け、そのうえで近いほう)、無線「ミサイル！ 囲まれてる！」、カメラは `EndingCamera::HoldAt`(真上寄り: 跳ぶ向きに450・前に300・上に1200)へ70Fでクレーンのように引き上がる。
  - `Ambush`: まわりの楕円(横は床の端まで・最大230、前後650)に7発、15F から9Fおきに予告(Kingmech の MissileWarning/Fall/Explode を TunnelEnding が自分で読む。20倍)→ 30F で落ちる → 45F で爆発(小さく揺れる)。70F にプレイヤーの足元へ大きい1発(32倍＋前後に2つ)→ 115F で炎と煙に包む(大きく揺れる)。
  - (11/21 更新)**爆発の後に一呼吸**: 115F の大きい爆発の4F後にプレイヤーを隠す(`Player::SetHidden`)→ 137F で列車の外からの引き(`HoldAt` の長さ0=カット。跳ぶ向きに1500・前に650・上に40、夜の街を背に)へ切り替え、爆発を2回重ねて燃え続けさせる → 155F で無線「……応答して！」→ 210F で爆風を上げて姿を戻し `StartJump`。
  - `StartJump`: `PlayerStateEndingJump`(スキル血殺の分身と同じ `Dodge_Combat_F` の13Fの姿勢で止めて、横20・上30で大きく跳ぶ → 40F で落ちるアニメ。列車に置いていかれながら落ちる。当たり判定を切る・落下死しない・タイムスケールで進む)、`SetTimeScaleForFrames(0.3, 45)` でスロー。前は上へ15だったので床を通り抜けていた。
  - `Jump`: 75F まで引きのまま見て、`FollowAt`(寄り: 跳ぶ向きに420・前に160・上に60 でついていく。45Fかけて移る)、130F から24Fで暗転(`EndingScreen::blackRate`)→ バトル終了 → いつものフェードでリザルト。
  - **飛び出す・落ちるエフェクト(11/22)**: Effekseer MCP で作った(1/20、20倍で再生。作業ファイルは同じ名前の .efkefc、画像は `data/Effect/Train/Texture/TE_Smoke/TE_Spark/TE_Glow.png`=Kingmech のミサイルの画像のコピー)。
    - `data/Effect/Train/TrainLeapBurst.efk`: 煙を突き抜ける。+Z(飛び出す向き)へ押し出される暗い煙の塊(Punch)、+Z に垂直な面に広がる煙の輪(Ring、Circle の軸Z+EffectsRotation)、+Z へ飛ぶ火の粉(Embers)、閃光(Flash)。`StartJump` で囲まれた場所に、Y回転=跳ぶ向きで再生。
    - `data/Effect/Train/TrainFallTrail.efk`: 落ちる間。煙(Smoke)と火の粉(Embers)は WhenCreating でその場に残る=上へ尾を引く、風の筋(Wind)はついていく円の上から上へ流れる細長い光(移動方向ビルボードなので縦長に作る)。ずっと出続けるので、`Jump` の間は毎フレーム位置をプレイヤーの足元に合わせ、暗転し終わったら止める。
    - `PlayerStateEndingJump` で足の白いもや・肩の風の筋(ダッシュと同じ)も出す。
  - **トンネルの外の線路**: トンネルのモデルは壁と線路が同じメッシュなので、出口より先は線路だけのモデル `data/Stage/TrainTunnel/TrainTrack.mv1`(`AsyncData::TrainTrackModel`)を、トンネルと同じ位置・間隔で描く(`Stage::DrawTunnel`)。明るさ `kTrackColorScale`(0.7)。
    作り方: `tools/TrainTunnel/build_track.py`(TrainTunnel.blend を開き、SubwaySection.fbx からレール・ボルト・配線・床下の配管だけを取り、下に高架のコンクリートの床を足して build_tunnel.py と同じ並べ方・大きさにする)→ `tools/FbxToMv1/export_x.py`(TrainTrack dif=1.0)→ `convert.exe flat`。Blender は `C:\Users\tsyts\tools\blender-5.3.0-windows-x64\blender.exe`。
  - `EndingCamera` の `HoldAt` / `FollowAt` はカットせずなめらかに動く。車両の上の物を通り抜けないように、上がるときは先に上へ、下がるときは先に横へ動かす。
  - 無線の字幕は `EndingUI`(`EndingScreen` の radioIndex)。字幕の文は EndingUI.cpp の `kRadioLines`。(飛び降りる場所の光は 11/22 に消した)
- リザルトの「次へ」で次のステージへ: `StageInfo::nextStage`(Num ならステージセレクト)。列車 → チュートリアル → ステージ1。リトライは今まで通り同じステージ。
- チュートリアルの始まり: ~~`PlayerStateDropIn`~~ → **11/22 にステージ1と同じ登場演出に作り替えた(下の欄)**。DropIn は消した。
- 確認: Release で `-bench -stage=2 -ending` を流して撮った。確認用の `-ending` はコンテナの間から始まり、手前のコンテナで隠れるので、一時コードでプレイヤーを最後の敵のいる所(0,0,22400、最後尾の平台車)に置いて撮った(一時コードは消した): 真上から予告の円 → 着弾 → 大きな爆発 → 外からの引きで燃える列車と夜の街・無線 → 爆風から大きく飛び出して空へ → 寄りで落ちる。`-stage=4` で落ちてきて着地 → 背中へ回り込むのも撮った。**まだ**: 実際に倒してからの通し、飛び降りる場所に歩いて近づいて始まること、リザルトの「次へ」でチュートリアルに入ること(ボタンを押す確認をしていない)。
- 気づいたこと: 別の作業の一時コード(`-dashtest`、`[TEMP_TRAIL]`、Application.cpp と Player.cpp)が入っている。ゲームを起動したままだと DxLib の二重起動の防止で確認用の exe が起動直後に終わる。

### 2026-11-22 列車のエンディングの Escape(ロゴの後に歩いて飛び降りる場所を探す)を消した
- ユーザー:「探す部分が冗長」。流れは Logo → **Ambush** → Jump → 暗転してリザルト(前は Logo → Escape → Ambush)。
- 検討して採らなかった案(会話で): Escape の代わりにダッシュ・ジャンプを教える短い区間を足す(列車の上で追われる / 新しい短いステージ / チュートリアルステージの頭に足す / 列車がガタンと止まって横に区画が出てくる)。ダッシュは列車の頭の `Tutorial,Move` の2ページ目で教えている。**ジャンプはまだどこでも教えていない**。
- `TunnelEnding`: `Phase::Escape`・`StartEscape`・`UpdateEscape`・`kRadioDelay`・`kStartRange/Height`・`kAutoStartFrame`・`kMarkerInset`・`m_jumpMarkerPos` を消した。Logo が `kLogoLength` たったら(イベント中でなければ)`StartAmbush`。
  - `FindJumpEdge` は `StartAmbush` の中で呼ぶ(跳ぶ向き `m_jumpOutDir` と楕円の幅 `m_edgeDist` に使う)。
  - ロゴの間はもう `EndingCamera` なので、`StartAmbush` は今のカメラが EndingCamera でないときだけ切り替える(そのまま続けてクレーンへ)。
  - 無線の番号を詰めた: `kRadioAmbush` 0・`kRadioBeat` 1。EndingUI の `kRadioLines` から「この先の駅に検問がある…」を消した。
- `EndingScreen` の `isJumpMarker` / `jumpMarkerPos`、`EndingUI::DrawJumpMarker`・`m_glowHandle`・`m_frameCount`・`kMarker〜` を消した。
- 確認: Release(x64)でビルドは通った。`-bench=2900 -stage=2 -ending` を20Fおきに撮った(一時コード・消した): 2100F でロゴが消える → 2120F で無線「ミサイル！囲まれてる！」とクレーンで上がる → 予告の円・爆発 → 外からの引き・「……応答して！」→ 飛び出して落ちる → 暗転。**実際に最後のフェーズを倒しての通しはまだ**。
- (追記)「やっぱり少しほしい・前より短く」で、**Logo の後に `Walk`(`kWalkFrame` 150F=2.5秒)**を足した。目印・無線・カメラの切り替えは無し(ロゴの間と同じ引きの EndingCamera のまま歩ける)。たったら(イベント中でなければ)`StartAmbush`。前の Escape は近づくか480F。撮って、ロゴが消えてから約150F 後に囲まれるのを確認した。
- 注意: `-ending` を付けて起動すると、次のステージでもエンディングの開始が呼ばれてすぐリザルトになる(トンネルの無いステージは即終了)。確認用の引数のせい。

### 2026-11-21 バズーカのミサイル(EnemyBazookaMissile)
- 挙動(会話で決めた): 撃った瞬間のプレイヤーの位置を着弾点に固定。始点→着弾点を割合 `m_rate`(0〜1)で進み、横・縦を `sin(π × rate × 山の数)` でずらす(0と1でずれが0なので必ず着弾点に落ちる)。毎フレーム `kSpeed / 距離 × タイムスケール` を足す(どの距離でも同じ速さ)。
  - 横の向き = 上 × 進む向き、縦 = 進む向き × 横(上が正)。幅は距離に比例(横0.2・縦0.15、上限400/300)、1発ごとに0.7〜1.0倍、左右はランダム。値は .cpp 先頭。
- `Character/Enemy/Bazooka/EnemyBazookaMissile`: Phase = Fly / Explode / Finished。爆発するのは ①飛んでいる間の判定がプレイヤー(どの判定でも。ジャスト回避の判定は除く)か StaticObject に触れた ②前の位置→今の位置の線がステージのモデルに当たった ③着弾点に着いた。ほかの敵は無視。
  爆発は Kingmech のミサイルと同じ `FixedAttackCol`(半径190・4F・攻撃力30・きりもみ)＋爆発のエフェクト。飛ぶ判定はダメージを持たない(2重に当たらない)。
- `EnemyBazookaMissileCol`(新規、Collider 継承、トリガー): 触れたかを覚えるだけ。`SetPos` で `m_rb.m_pos` も入れる(ApplyPos は判定の後に呼ばれるため)。ステージは `m_stage` から取る。
- 予告: Kingmech の `MissileWarning.efk` を着弾点に出し、再生の速さを `45 ÷ 着くまでのフレーム数` にして着弾と合わせる。爆発で止める。System の Bazooka の読み込みに予告・爆発のエフェクトを足した。
- **見た目は仮**(`DrawCapsule3D` の橙のカプセル)。ユーザーが書きかけていた `AsyncData::EnemyBazookaMissileEffect` は AsyncData に無かったので外した。エフェクトを作ったら Draw を置き換える。
- 撃つ流れ: `EnemyAttack` の判定が出るフレームで1回 `EnemyBase::OnAttackFire()`(仮想)。`EnemyBase::UseAttackCol()` が false の敵は近接の判定を作らない(バズーカ)。
  撃つ位置は `EnemyBazookaWeapon::GetMuzzlePos()`(RPG7 の全メッシュの範囲で Z 最大・XY 真ん中を、モデルの行列でワールドへ)。
- 持ち主: `EnemyBase::TakeFiredMissiles()` で `EnemyManager::m_missiles` に渡す(撃った敵が倒されても飛ぶ)。Update・Draw・`DebugClearEnemies` で回す。ただし判定の持ち主は撃った敵なので、**敵が消え終わった後の爆発はダメージが入らない**(AttackCol が持ち主を見るため)。
- 確認: Debug(x64)でビルドは通った。一時コード(消した)でデモステージのバズーカ2体に90Fごとに撃たせ、約6300先のプレイヤーへ飛んで手前で触れて爆発することをログで見た(落ちない)。**画面での見え方・実際の攻撃からの発射はまだ**。
- **`EnemyBazookaAttack.csv` の attackRange が 200(近接のまま)**なので、近づいてから撃つ。遠くから撃たせるなら大きくする。予告の円は近いと一瞬で終わる。
- (追記)攻撃CSVにミサイルの行(index 1、AttackShot1、attackColStart 25 で撃つ、attackRange 1500)。撃つのは `kMissileAttackIndex`(1)の攻撃だけ(`EnemyBazooka::UseAttackCol` / `OnAttackFire`)。殴り(index 0)は近接の判定のまま。
- (追記)警戒(`EnemyBase::CautionMove`)の後ろへ下がる速さに `backSpeed` の上限を付けた(半径1500で近くから警戒に入ると 240/F で吹っ飛んでいたため)。
- (追記)**ユーザーが自分で書くことになり、ミサイルの処理の中身を消して TODO にした**(関数・定数・メンバーは残してある)。
  TODO の番号順に進める(手順1〜10。一覧は `EnemyBazookaMissile.cpp` の先頭)。中身を消したのは `EnemyBazookaMissile.cpp`・`EnemyBazookaMissileCol.cpp`・`EnemyBazooka::OnAttackFire / TakeFiredMissiles`・`EnemyManager::UpdateMissiles` / Draw のミサイル / `DebugClearEnemies` の clear・`EnemyBazookaWeapon` の弾頭の先。
  残してあるもの: 撃つタイミング(`EnemyAttack` の `OnAttackFire` 呼び出し・`UseAttackCol`)、System の予告・爆発のエフェクトの読み込み、警戒の上限。今は撃っても何も出ない。
- (11/23)ユーザーは手順4まで書いた。**RPG7 に弾頭の先の空のフレーム `Muzzle` を足した**(撃つ位置をメッシュの範囲から求めるのをやめるため。ユーザーが選んだ)。
  - `RPG7.x` に `Frame Muzzle`(メッシュ無し、位置 (0, 3.828, 49.864) = `Rocket` の先端の面の中心)を `Rocket` と `Launcher` の間に足し、`tools/FbxToMv1/keepmat.exe`(新規。.x を mv1 にし、マテリアルの色は元の mv1 からコピー。ログは `keepmat_log.txt`)で `RPG7.mv1` を作り直した。形・色は元と同じ。フレームの番号は Rocket=0 / Muzzle=1 / Launcher=2 に変わった(番号で使っている所は無い)。
  - 手順5の `EnemyBazookaWeapon` の TODO(①メッシュの範囲・②VTransform)は古い書き方のまま。`MV1SearchFrame(m_modelHandle, "Muzzle")` を覚えて、`MV1GetFramePosition` で取ればよい(ユーザーが書く)。**ゲームでの確認はまだ**。
- (11/23)**ユーザーが手順1〜10を書き終えた**。勉強用の TODO コメントは全部消して一言のコメントにした(`EnemyBazookaWeapon.h` の使わない `m_muzzleLocalPos`、`EnemyBazookaMissileCol.h` の `m_pos` も消した)。
  - まだのこと: `DebugClearEnemies` の `m_missiles.clear()`(`//TODO` の1行で残してある)、`Init` の予告の速さが距離0で0割り、`UpdateFly` でステージのハンドルが -1 でも `MV1CollCheck_Line` を呼ぶ(落ちはしない)。
- (11/23)**ミサイル弾のエフェクト** `data/Effect/Bazooka/BazookaMissile.efk`(.efkefc も同じ所。Effekseer MCP で作成)。Kingmech の `MissileFall` と同じ作り(本体のモデル・炎・噴射の光・光の尾(Track)・残る煙)を半分の大きさ・横向きにしたもの。1/20 で作って20倍で再生(長さ約60)。
  - 先端が原点で **-Z が前**(ゲームでは +Z が後ろになるため)。`Rocket`(None、X 90°で尾を +Z へ)の下に Body / Flame / Exhaust / Trail / Smoke。煙と尾は「生成時のみ」なので、コードで位置を動かすと後ろに残る。
  - `Rocket`・Body・Flame・Exhaust は「親が消えたら消す」。爆発で `StopRoot` すると本体と炎はすぐ消え、煙と尾は消えるまで残る(Rocket に付けないと本体が着弾点に残った)。
  - 素材は Kingmech のコピー(`Model/Missile.efkmodel`、`Texture/MissileGlow / MissileSmoke / MissileFire / SparkStreak.png`)。
  - コード: AsyncData `EnemyBazookaMissileEffect`(System の Bazooka で読む)。`EnemyBazookaMissile::Init` で再生、`UpdateFlyEffect` で毎フレーム位置と向き(yaw = atan2(x, z)、pitch = -asin(y)。X が pitch、Y が yaw)、`Explode` とデストラクタで `StopRoot`。仮のカプセル(`Draw`)と EnemyManager の Draw のミサイルは消した。
  - 確認: デモステージ(`-bench -stage=1`)で一時コードでバズーカに撃たせて横から追って撮った(消した)。銃口から出て先端が前、上がるときは上・下がるときは下を向く、煙が後ろに残る、爆発で本体が消える。**実際の攻撃からの発射・近い距離での見え方はまだ**。

### 2026-11-21 列車とステージ1の間にもう1ステージ挟む(決定・まだ作らない)
- 原作は列車から落ちてそのまま Ch1 だが、ここでは**列車のエンディングの後に、操作させるステージを1つ挟んで街(ステージ1)へ向かわせる**。原作から外れてよい(ユーザー)。
- 決定した形(会話で出した8案のうち「1. 高架下・操車場から地上へ」):
  - 流れ: 列車が止まる → 降りて高架下の操車場 → 地下鉄の駅 → 階段を上がって通り → ビルを登って屋上 → 縁から飛び降り → ステージ1の登場演出(ビルの縁 → 跳ぶ → 突き下ろし → 着地。11/20)へつなぐ。
  - 遊び: 戦闘を少しと、登る・進む。地下 → 地上 → 屋上とだんだん上がって街が見えていく構成。
  - 使い回し候補: ステージ1で使った Metro のアセット(柱・照明・案内板・ベンチ・車両・線路・トンネル)、列車の車両、今日の夜の空(`TrainOutside` のスカイボックス)。
- **次はまず素材探し**(ninja_motion の Cyberpunk_Megapolis・TrainStage/Props などで、操車場・高架下・駅・通り・非常階段/登る所に使える物を撮って並べる。`GateAssetTool.Survey` / `TrackPropTool.Survey` と同じやり方)。
- 未決: 置き場所(ロゴ → リザルト → この面 → ステージ1 を案として出した)、敵の量、台詞を入れるか、`StageType` の番号。
- ほかに出した案(採らなかった): 塔を登る / 屋根を走って追手から逃げる / 列車の上でもう1面 / 潜入(暗殺で進む) / 落ちながら遊ぶ / 線路を歩くだけの小休止 / 屋上のハブ。
- (追記)**壁キック・壁走り・暗殺を教えるチュートリアル用の短いステージ**。前半は工業・錆・コンクリ(岩っぽさ)で、**途中(駅の階段を上がった所など)から一気にサイバーの街に変わる**。サイバー側は手持ちの Cyberpunk Megapolis・Metro で作る。
- (追記)前半の素材の候補(Unity Asset Store の無料。ninja_motion は **Built-in**・Unity 2022.3.62f3。まだ「マイアセットに追加」していない):
  - 本命(Built-in で使える・2022.3 で入る):
    - RPG/FPS Game Assets (Industrial Set v2.0) / Dmitrii Kutsenko(id 86679、204MB、評価96件)… 工業のモジュール100点以上。高架下・操車場の壁・建物の主役。
    - Abandoned Factory (Lite) / Tirgames(62597、509MB、2022.3.62 で作成)… モジュールの建物2つ・クレーン・ゲート・樽・配電盤。
    - Modular Industrial Catwalk Kit [Free] / LineKotsi(287064、87MB)… 橙の足場・階段・梁。**Built-in の材質は入っていない**(URP の材質。`CyberStageTool.MainTexProp` は `_MainTex`/`_Base_Color` しか見ないので `_BaseMap` を足す)。
    - Metal and Concrete Barriers / Abandoned World(231794、Built-in のみ)… 黄黒の柵・コンクリの塊(列車のハザードテープと続く)。
    - Underground Industrial Models / Mario Haberle(69927、0.6MB)… 地下の柱・配管。
    - 岩: HQ Rock Pack Free / DNK_DEV(83388)、Scanned Rocks with Moss and Snow(22070)。
  - 注意: Industrial Zone Modular Pack(142157、運河・工事現場・格納庫など中身は良い)と Modular Sewer Props(277458)は **Unity 6 で作られている**ので 2022.3 に入らないかもしれない。Worn Sci-Fi Horror Tunnel(409446)・Mines and Cave Set(305701)・Frame Scaffold(357020)は **URP のみ**。
  - 次: ユーザーがマイアセットに追加 → ninja_motion にインポート → `Survey` と同じやり方で撮って並べて決める。
- (追記)本命の7件を**マイアセットに追加した**(ブラウザでユーザーがサインイン → Claude が追加。Industrial Set v2.0 は 8/12 から持っていた)。
  - **Industrial Set v2.0 だけ ninja_motion に取り込んだ**(`Assets/RPG_FPS_game_assets_industrial/`、プレハブ134個。ProjectSettings は入っていない)。中身: 錆びた倉庫(Hangar_v1〜v4)・コンクリの塀(長さ 4〜18.7m、高さ3m)・門・コンテナ(8x3x3m)・配管・タンク・高低差のある床と道。操車場に合う。
  - 残り6件(Abandoned Factory Lite 509MB・Catwalk 87MB・Barriers 75MB・Underground 0.6MB・HQ Rock 50MB・Scanned Rocks 83MB)は**まだダウンロードしていない**(Asset Store のダウンロードは Unity エディタの Package Manager からしかできない。HQ Rock Pack は Unity 6000.0.33 で作られていて 2022.3 では落とせないかもしれない)。
  - (追記)**残り6件もダウンロードして取り込んだ**(Claude が Unity の Package Manager を画面操作でダウンロード → Unity を閉じてバッチモードで `-importPackage`)。フォルダ: `Assets/TirgamesAssets`(Abandoned Factory、プレハブ79)・`Assets/LineKotsi`(Catwalk 11)・`Assets/Abandoned World`(Barriers 9)・`Assets/Props`(Underground 6)・`Assets/Dnk_Dev`(HQ Rock 3)・`Assets/ScannedRocks`(27)。
    - Abandoned Factory の中に「`com.unity.postprocessing` を依存に足す」指定(packagemanagermanifest)があったので、**それを抜いて作り直したパッケージで取り込んだ**(manifest は変えていない。manifest の差分は 11/13 の Unity MCP のときのもの)。デモのシーンのポストエフェクトは外れている。
    - Catwalk と HQ Rock は URP の材質(Unity ではピンク)。Underground(`Assets/Props`)と Scanned Rocks は**100倍の大きさ**(cm のまま)。書き出すときに直す。
    - 見た目: Abandoned Factory は窓の割れた高い壁(Factory1Wall 18x9.9m)・柱・屋根・階段・門・クレーン・配電盤。Underground は黄色の帯の柱・ダクト・金網。
  - (追記)**教える順番(ユーザーが決めた)**: ①壁キック → ②壁走り → ③暗殺 → ④壁走りを連続させて空中暗殺 → ⑤少しだけ戦闘 → ⑥とても長い壁キックで登って終わり(屋上 → ステージ1の飛び降りへ)。
    - Claude の案: サイバーの街に切り替わるのは③の後。①〜③は工業(今回の素材)、④〜⑥は Megapolis。⑥は高層ビルの間を登る。**切り替えの場所はまだ確認中**。
    - 前に出した間取り(暗殺 → 空中暗殺 → 壁走り → 壁キック → 屋根で切り替え)は使わない。
    - **切り替えは③の後に決定**(ユーザー)。
  - (追記)**Unity で組んだ(1回目)**: `ninja_motion/Assets/Editor/TutorialStageTool.cs`(新規)→ `Assets/Scenes/TutorialStageScene.unity`。メニュー `Tools > Tutorial Stage`。バッチ `-executeMethod TutorialStageTool.BuildAndShots`(画像は `Library/TutorialStageShots/`)。
    - CyberStageTool の部品(Floor・Block・RunWall・KickZone・Enemy・Area・StageLight・Prop・建物の列)をそのまま使う。まとまりの名前もステージ1と同じ(CyberStage / _Collision / _WallZones / _PhaseAreas / EnemySpawns)。工業の素材は自前の `Place`(Assets/Props は 1/100)。
    - **(11/22 に間取りを作り直した。今の形は「2026-11-22 チュートリアルのステージを作り直した」の欄)**
    - 寸法(m、+Z へ進む、スタートの床 y0): 操車場 z-6〜14 → ①縦穴 z14〜22(幅2.5m・高さ5m)→ 荷揚げ場 y5 → ②溝 z34〜48(14m)を左の壁(x-4)で壁走り → ③倉庫 x±14・z64〜88(見張り1体 z81、奥を向く)→ 裏口 z88 から街 → ④溝 z102〜130 の右(x+2、z98〜118)→ 左(x-2、z110〜130)で連続壁走り → 中庭 y1 の見張り(z135、奥を向く)へ空中暗殺 → ⑤中庭で3体(z150〜156)→ ⑥縦穴 z160〜168・y1〜31(30m)→ 屋上 z168〜184、縁 z184。
    - 敵の phase/group は仮(1/T1・2/T2・3/T3)。エリア Area_Assassin・Area_Battle・Area_Goal。
    - (1回目の時点の残り。下の「ゲームへの書き出し・登録」で書き出し・登録・遷移表・夜の空・色は済んだ)チュートリアルの画像、Catwalk・HQ Rock(URP の材質)は未使用。
  - (追記)**ゲームへの書き出し・登録(11/21)**:
    - Unity: `CyberStageTool.ExportAs(フォルダ, ファイル名, 番号, 区画→色)` を足した(書き出し先・番号を差し替えて `Export` を呼ぶ。見えない面のデータはステージ1用なので使わない)。`CyberStageTool` の `GameStageDir` / `StageNo` は const から static に、`SectionZoneOverride`、色 `Zones` に 11番(冷たい灰色、チュートリアルの工業)を追加。
    - `TutorialStageTool`: メニュー `Tools > Tutorial Stage > 2. Export To Game (mv1)`。バッチは `OpenAndExport`(保存したシーンを開いて書き出す)/ `BuildShotsExport`(作り直し＋画像＋書き出し)。エディタを開いたままなら `Library/TutorialStageRun.txt` に関数名を書いてエディタを前に出すと1回実行する。
    - 書き出し先: `data/Stage/TutorialStage/TutorialStage.mv1`・`TutorialStageCol.mv1`・`tex/`、番号 006 の `Enemies/Enemies006.csv`・`WallZones/Stage006.csv`・`PhaseAreas/Stage006.csv`・`Lights/Stage006.csv`。見た目 約14.6万三角形、当たり判定 888三角形。
    - 区画の色: T01〜T04・T90 = 11(冷たい灰色)、T05/T06 = 4(赤紫)、T07 = 2(紺)、T08 = 9(赤)、T09 = 1(青紫)。
    - **入りの区画の床・壁を工業の素材にした**(ユーザー:「ステージ1と似ている、特に床」)。`ApplyIndustrialSkins` で CP_ の材質を Tirgames の材質に差し替える: 操車場・縦穴の床 = しみのあるコンクリート板(CommonConcrete04)、縦穴の壁 = CommonConcreteWall01、荷揚げ場の床と斜面 = 縞鋼板(CommonMetalDiamond01)、溝の両側の壁 = 錆びた波板(CommonSteelRoof01)、溝の底・倉庫の床 = CommonConcrete05、台の側面 = CommonConcreteWall02。壁走りの看板(水色の枠)はステージ1と同じまま(壁走りできる目印のため)。
    - 戦闘の3体(T3)は Idle(最初から発見済み)、屋上から見る街の列(z200)は地面を y1 にした。
    - ゲーム: `StageType::Tutorial`(5番目「チュートリアル」、番号6、夜のフォグ・ステージ1の空、目標タイム180秒)、`AsyncData::TutorialStageModel / ColModel`(`System::LoadStage`・解放)。遷移表 `PhaseStage006.csv`: `0 Start→1`、`1 AllDead T1→2`、`2 AllDead T2→3`、`3 AllDead T3→4`、`4 EnterArea Area_Goal→-1 GameClear`。Area_Assassin・Area_Battle は遷移表では使っていない(チュートリアルの画像を出すときに使う予定)。
    - 確認: Release でビルド、`-bench -stage=4` で読み込み・正常終了。一時コードでプレイヤーを各区画に置いて撮影(操車場・縦穴・荷揚げ場・倉庫・街・中庭・屋上)。**実際に通しで遊ぶ確認はまだ**(壁キック・壁走りで本当に渡れるか、見張りの暗殺・空中暗殺の位置、屋上で終わるか)。倉庫の壁の窓・扉の穴から紫の空が見える。
    - 列車のエンディングからこのステージへつなぐ処理・チュートリアルの画像はまだ。
  - (追記)**見えない面を省いた(11/21)**: 見た目 145765 → 71345 三角形(約半分)、頂点 約24万 → 約12万、mv1 1.35MB → 0.84MB、メッシュ 12 → 10。
    - **シーンを直したら `Tools > Tutorial Stage > 3. Bake Hidden Faces And Export`**(調べ直して書き出す。約30秒)。`2. Export` は保存してあるデータで省く。データは `ninja_motion/Assets/TutorialStage/VisibilityBake.bytes`(物の形と置き場所で引くので、動かした物は全部の面が出る)。
    - 調べ方はステージ1と同じ `CyberStageVisibility.Bake`(歩ける所から立方体の6面に描いて、映った三角形を残す)。ステージ1用の値は変えずに、`CyberStagePolish.SeedOverride`(種)・`CyberStageVisibility.BakePathOverride`(保存先)・`ExtraPoints`(追加の位置)で差し替えられるようにした。`CyberStageTool.ExportAs` の最後の引数が保存先(null なら省かない)。
    - チュートリアルの種は区画ごとに11個(`TutorialStageTool.BakeSeeds`。壁キック・壁走りでしか行けない所はつながらないため)。追加の位置は壁走りの通り道・短い縦穴・長い縦穴を登る途中(`BakeAirPoints`)。調べた位置は2823。
    - 確認: 省く前と後の mv1 を同じカメラで描いて比べる DxLib のツール(scratchpad の viscmp、明かりなし)で、通り道の210点 × 6方向 = 1260視点。違うピクセルは全体の 0.0041%、一番多い視点で 0.16%。Release の `-bench -stage=4` で読み込み・正常終了。
    - ゲームの中で撮って比べる方法は、カメラの動きが毎回少しずつ違い、同じデータでも 1〜6% 差が出るので使えなかった。
  - (追記)**最後の長い縦穴は自動で登ってリザルトへ(11/21)**: `Stage/TutorialFinale`(新規、vcxproj/filters に登録。SceneMain がチュートリアルのときだけ作り、`m_ending` の後で Update)。
    - 縦穴のゾーン `Kick_Long` の中で壁キック(`Player::IsWallKicking`)したら始める: 操作を止める(`SetIsEventPlaying`。HUD も消える)、`Player::SetAutoWallKick(true)` → `PlayerStateWallStay` が張り付いて6F(`kAutoKickDelay`)で自動で蹴る。
    - カメラは `EndingCamera::RiseAlong`(縦穴の後ろから見る): ゾーンの長いほうの横の軸(チュートリアルでは Z)の、今のカメラがいる側から見る。**横の位置(カメラも注視点も)は縦穴の中心の線に固定し、高さだけプレイヤーについていく**(左右に蹴っても横に揺れない。高さも `kRiseFollowRate` 0.06 でならす)。距離は縦穴の端+3.5m から +22m 遠ざかり、プレイヤーより上 1.5m → 7m へ、360Fかけて変える。最初の40Fで前のカメラからなめらかに移る。
      (最初は `HoldAt` で後ろ上へ遠ざかる形だったが、蹴るたびに横に揺れると言われて変えた)
    - ゾーンの上(位置+半分の高さ)の7m下まで登るか720Fたったら、40Fで暗転(`EndingScreen::blackRate`)→ バトル終了 → リザルト。「次へ」でステージ1。遷移表の Area_Goal(屋上)も残してある。
    - `Stage::FindWallZoneData(name)` / `IsInWallZoneNamed(name, col)` を足した。ゾーンの名前は Unity の TutorialStageTool の `KickZone("Kick_Long", …)` と同じにすること。
    - 確認: 一時コードで縦穴の底に置き、左を押しながら A を押す入力を流して撮った(一時コードは消した): 壁キックで始まる → 自動で左右に蹴って登る・カメラが上へ遠ざかる → 暗転 → リザルト → (入力の A で)次へ → ステージ1の読み込み、まで動いた。`RiseAlong` にした後も撮って、縦穴が画面の真ん中に固定されたまま上へ遠ざかるのを見た。**実際に操作しての確認はまだ**。
    - 注意: 確かめている途中(11/21 23:55〜23:59)に、終わるときに異常終了(ntdll のヒープ破損・d3d11)が4回出たが、そのあと同じ条件で8回流して出なかった。別の作業が Player.h などを書き換えている最中にビルドしたため、食い違った exe になっていた可能性が高い(確定はしていない)。また出たら教えてもらう。
  - 撮影用のツール `ninja_motion/Assets/Editor/AssetSurveyTool.cs`(新規。`ShootFolders -surveyFolders "Assets/a;Assets/b"` でまとめても撮れる): `-executeMethod AssetSurveyTool.ShootFolder -surveyFolder Assets/xxx -surveyName xxx` で、フォルダの中のプレハブを全部撮って `Library/AssetSurvey/<name>/`(プレハブ名.png と list.txt に大きさ・三角形の数・シェーダー)。

### 2026-11-19 攻撃CSVにヒットストップのフレーム数(hitStopFrame)
- 敵の攻撃CSV 6つ: `hitStopTime` の後に `hitStopFrame`(空欄なら0)。`EnemyAttackNode::hitStopFrame` / `EnemyAttackNodeType::HitStopFrame`、Enemy Debug の詳細に「HitStop Frame」。
- プレイヤーの `ComboChain01.csv`: 今までヒットストップの列は無かった(`PlayerStateAttackBase.cpp` の定数 `kHitStopTime` 0.1 を使っていた)。`isKirimomi` の後に `hitStopTime`(0.1) / `hitStopFrame`(0) を足し、後ろの `ComboNodeType` を2つずつずらした(SlashStart は 28)。落下攻撃の着地の判定は定数のまま。
- `AttackData::hitStopFrame` に入れて AttackCol まで届く。**まだどこからも使っていない**(ヒットストップの処理は `AttackCol.cpp` の `SetTimeScaleInterFace` がコメントアウトのまま)。
- `tools/SwordSlashProbe/probe.cpp` の列番号も2つずらした(ツールのビルドはしていない)。
- MSBuild(Debug x64)は出力先を一時フォルダにしてビルド・リンクまで通った。ゲームでの確認はまだ。
- (追記)`hitStopFrame` の後に **`ownHitStop` / `ownHitStopFrame`**(攻撃した側のヒットストップ、空欄なら0)を敵・プレイヤーの CSV に足した(今の値は 0.1 / 0)。`AttackData` / `EnemyAttackNode` / `ComboNode`、Enemy Debug(Own HitStop / Own HitStop Frame)。`ComboNodeType` はまた2つずらした(SlashStart は 30)。probe.cpp も同じ。ビルドは通った。
- (追記)**ヒットストップの処理を入れた**(`AttackCol.cpp`)。プレイヤーの攻撃: 当たった敵に `SetTimeScaleInterFace(hitStopTime, hitStopFrame)`、プレイヤーに `SetOwnTimeScale(ownHitStop, ownHitStopFrame)`(1振りで最初の1体のときだけ)。敵の攻撃: 当たったプレイヤーと攻撃した敵に同じく。
  - フレームが0なら呼ばない(`SetOwnTimeScale` は time=0 だと1.0に戻らないため)。全体のタイムスケールが1未満(必殺技・ジャスト回避・ガードブレイクのチャンス)と必殺技の攻撃(`UltAttack`)では入れない(ジャスト回避の `ownTimeScale` を上書きしないため)。
  - 今の CSV は hitStopFrame / ownHitStopFrame が全部0なので、**値を入れるまで何も起きない**。ビルドは通った。ゲームでの確認はまだ。

### 2026-11-19 CSVの読み直しのキーを Q → F8 に
- Q はキーボードの LT と同じで、必殺技と一緒に読み直しが起きていたので、空いていた **F8** にした(プレイヤーの ComboChain、敵・ボスの攻撃CSV・ステータス。押した瞬間だけ)。変数は `m_wasReloadPressed`。
- **このメモの前の欄に出てくる「Q で読み直す」は今は F8**。I キー(ボスのアニメCSV)はそのまま。ビルドは通った。

### 2026-11-19 攻撃CSVに allTimeScaleFlag(ヒットストップを全体のタイムスケールで行うか)
- 敵の攻撃CSV 6つは `ownHitStopFrame` の後、`ComboChain01.csv` も `ownHitStopFrame` の後に `allTimeScaleFlag`(1なら全体、0・空欄なら個々。今は全部0)。
- `AttackData` / `EnemyAttackNode` / `ComboNode::allTimeScaleFlag`、`EnemyAttackNodeType::AllTimeScaleFlag`、Enemy Debug の「All TimeScale」。`ComboNodeType` は `AllTimeScaleFlag = 20` を足して後ろを1つずらした(SlashStart は 31)。probe.cpp の列番号も同じ。
- **値は AttackCol まで届くだけで、まだ使っていない**(全体で止める処理はユーザーが書く)。ビルドは通った。
- (追記)**`allTimeScaleFlag` が true の攻撃は全体のタイムスケールで止める**(`AttackCol.cpp`、プレイヤーと敵の攻撃の両方)。`System::SetTimeScaleForFrames(hitStopTime, hitStopFrame)`(実フレームで数えて1.0に戻る。フレームは int に切り捨て)。このとき個々のヒットストップ・`ownHitStop` は使わない。false なら今まで通り個々。
  - 全体のタイムスケールが1未満のときは入れない条件はそのままなので、全体のヒットストップの最中に別の攻撃が当たっても延びない。ビルドは通った。ゲームでの確認はまだ。

### 2026-11-19 ジャンプの足の軌跡(NG4 のヤクモの白いもや)
- 参考: ユーザーの録画 `Videos/画面録画/画面録画 2026-11-19 153129.mp4` の 35.1〜35.6 秒(宙返りのジャンプ)。足の通り道に白い半透明の筋が尾を引く(調査は `../EffectTools/YakumoMoveRef/README.md` の追記)。
- **刀の軌跡(`PlayerSwordTrail`)を足にも使う**。`PlayerSwordTrail::Style`(長さ・最小移動・もや/線の束/加算/ふちの濃さ・薄くなり方)を足し、`SetStyle` で変えられるようにした。標準は今までの刀の値(刀の見た目は変わらない)。濃さが0の層は描かない。
- `Player::m_footTrail[2]`(0が左、1が右)。帯の根元 = 足首からすね(`calf_l/r`)へ `kFootTrailBaseRate`(0.6)、先 = つま先(`ball_l/r`)を足首→つま先の向きに `kFootTrailTipExtend`(0.5)伸ばした所(`GetFootTrailPos`)。値は `Player.cpp` 先頭の `kFootTrail〜`(長さ14F、もや160・線の束80・加算25・ふち0)。
- `Player::Update` で毎フレーム `SetFootTrailEmitting(false)`、`PlayerStateJump::Update` の最初で true(ジャンプの間だけ伸ばす)。点を足すのは刀と同じく `Player::Draw`(押し戻しの後の位置)。
- 確認: Debug・Release(x64)のビルドは通った。一時コードでステージ1のスタート地点で自動でジャンプさせて2Fおきに撮り、宙返りの間に両足の弧が出て消えることを確認した(一時コードは消した。画像は `../EffectTools/MoveWind/FootTrail/game_v1_crop.png`(最初の値)・`game_v2_crop.png`(今の値))。**実際に操作しての確認はまだ**(走りながらのジャンプ・壁走りの蹴り・落下(Fall)で出さなくてよいか)。
- 同じ日に Effekseer でダッシュの入り・ダッシュ中の膜・踏み切り・着地を作った(`../EffectTools/MoveWind/MoveWind_v1・v2`)。**まだゲームには入れていない**。v2 の踏み切り(足元から飛ぶ帯)は「足に追従していない」ので不採用。
- (追記)**壁キック(`PlayerStateWallKick`)・壁走りからの蹴り(`PlayerStateWallRunKick`)の間も足の軌跡を出す**(どちらも Update の最初で `SetFootTrailEmitting(true)`)。
- (追記)踏み切りのもや(地面から足へ伸びる帯、`m_takeoffTrail`)も作ったが、ユーザーの判断で**コードは全部消した**(画像 `game_takeoff_v1〜v3_crop.png` だけ残っている)。

### 2026-11-19〜20 地上ジャンプのエフェクト(JumpKick)とダッシュのエフェクト
- **地上ジャンプ** `data/Effect/Move/JumpKick.efk`(`AsyncData::JumpKickEffect`、1/20で作成・20倍で再生)。原作に無いので9案の絵からユーザーが選んだ「2 風の三日月」＋「6 踏み跡の残光」。
  - 中身: 床に平たい白い弧5本(回りながら広がる)＋遅れて大きく薄い弧3本＋両足の位置に青白い光＋足元から細い煙7本。作業ファイルは `../EffectTools/MoveWind/JumpKick_v2/`(v1 の輪・丸い砂ぼこり・小石は「安っぽい」でやめた。`JumpKick_v1/` に残っている)。
  - `PlayerStateJump::Enter` で `IsFloor()` のとき(コヨーテタイムのジャンプは出さない)、足元・プレイヤーの向き(`m_targetVec`)で再生。
  - 気になっている所: 足跡の光が丸い2つの点(ライトのよう)に見える、煙がほとんど見えない。まだ直していない。
- **ダッシュ** `DashStart.efk`(入り、約18F)・`DashFilm.efk`(体にまとう膜、ループ)。作業ファイルは `../EffectTools/MoveWind/MoveWind_v1/`。膜のモデル `Model/MW_Cocoon_a.efkmodel` とテクスチャ `MW_Film_a.png` は `../EffectTools/MoveWind/gen_movewind.ps1` で作った。
  - (11/20)「もっと控えめに」で膜を薄くした: 作業ファイル `DashFilm_v2.efkefc`(今の DashFilm.efk はこれ)。Film の濃さ 200→100、はがれる弧(Peel)は 6〜10F → 16〜24F おき・濃さ 255→140。前の版は `DashFilm.efkefc`。比べた画像 `../EffectTools/MoveWind/DashGame/compare_film_v1_v2.png`。
  - (11/20)**膜はやめた**(「膜もはがれる弧も変」)。`DashFilm.efk` は消した(入りの `DashStart.efk` は膜のモデル・テクスチャを使うので残している)。9案の絵から「2 体の横の速度線」と「4 肩から光の帯」を両方作った:
    - 速度線 `data/Effect/Move/DashLines.efk`(`AsyncData::DashLinesEffect`、ループ)。体の左右(x ±1.3〜2.3、高さ1〜8.5)の前に細い線を出して後ろへ速く流す。移動方向ビルボード(**画像の縦が進む向きになる**ので、線の画像は縦向き `MW_SpeedLineV_a.png`。`gen_movewind.ps1 出力先 a line` の横向きを90°回したもの)。作業ファイル `../EffectTools/MoveWind/DashRun_v1/DashLines.efkefc`。`PlayerStateFastRun` の `m_linesHandle`・`UpdateLines`(前の膜と同じく毎フレーム位置と向きを合わせ、Exit で止める)。
    - 肩の光の帯: 足の軌跡と同じ `PlayerSwordTrail` を `Player::m_shoulderTrail[2]`。`upperarm_l/r` から背中側12・外側10・下4、外側へ左右になびかせ(`m_shoulderSwayFrame`)、帯の面は外側45°に傾ける(真後ろのカメラだと帯が奥へまっすぐ伸びて見えないため)。値は `Player.cpp` 先頭の `kShoulderTrail〜`。`PlayerStateFastRun::Update` の最後で `SetShoulderTrailEmitting(true)`。
    - どちらを出すかは `PlayerStateFastRun.cpp` 先頭の `kRunEffect`。比べた画像 `../EffectTools/MoveWind/DashGame/compare_lines_ribbon_v2.png`。
  - (11/20)**肩の光の帯に決定**(`kRunEffect` = ShoulderRibbons)。「もう少し豪華に」で:
    - 帯専用の画像 `data/Effect/Move/Texture/MW_Ribbon_a.png`(やわらかい面＋芯の線＋ふちの線＋細い筋)と `MW_RibbonGlow_a.png`(まわりのぼんやりした光)。作り直しは `../EffectTools/MoveWind/gen_movewind.ps1 出力先 a ribbon`。`PlayerSwordTrail::SetTextures(線の束, ふち, もや)` で差し替えている。
    - 各肩に主と細い副の2本(`m_shoulderTrail[4]`、[左右*2 + 主/副])。副はさらに外へ8・上へ7・なびきの位相を1.6ずらす。長さ 主13F・副10F。
    - 光の粒 `data/Effect/Move/DashSparkle.efk`(`AsyncData::DashSparkleEffect`、ループ、作業ファイル `../EffectTools/MoveWind/DashRun_v1/DashSparkle.efkefc`)。肩の高さのまわりに小さな光の粒を出し、出た場所に残る(LocationEffectType=WhenCreating)ので、走ると後ろへこぼれて見える。`PlayerStateFastRun` は速度線と同じハンドル(`m_runEffectHandle` / `UpdateRunEffect`)で再生・追従・停止。
    - 比べた画像 `../EffectTools/MoveWind/DashGame/compare_ribbon_v2_v3.png`・`ribbon_v3_zoom.png`。
  - (11/20)「布っぽい」ので**細い風の筋に分けた**(上の2本の帯・`m_shoulderTrail` はやめた)。
    - 各肩に5本(`Player::m_shoulderStrand[2][kShoulderStrandNum]`、`ShoulderStrand` に軌跡・ずらし・位相・残りフレーム)。`UpdateShoulderStrands` で 出る8〜16F / 消える2〜7F をくり返し、出直すたびに場所(外 -4〜14・上 -6〜10・後ろ 0〜10)と位相を選び直す。軌跡は区切りが変わるので前の筋とはつながらない。
    - 描くときに `SetEmitting(ダッシュ中 && 出ている)`。幅の半分2・長さ12F。値は `Player.cpp` 先頭の `kShoulderTrail〜` / `kShoulderStrand〜`。
    - 画像 `MW_WindStrand_a.png`(途中でかすれて切れる細い線。作り直しは `gen_movewind.ps1 出力先 a strand`)、もやは `MW_RibbonGlow_a.png` を薄く(45)。
    - 比べた画像 `../EffectTools/MoveWind/DashGame/compare_ribbon_strand_zoom.png`(上=前の帯、中=4本・細め、下=今の値)。
    - 撮影のとき VS からゲームを起動中だと二重起動で弾かれるので、`-dashtest` のときだけ `SetDoubleStartValidFlag(TRUE)`(`Application.cpp`、[TEMP_TRAIL])。
    - (11/20 色の比較)`PlayerSwordTrail::Style` に `tintR/G/B`(もや・加算の線・ふちに掛ける。芯の線は白のまま、初期値255)。4案(今の白 / 淡い水色 / 白のまま0.75倍 / 水色＋薄く)を撮って比べ、**水色＋薄く** に決めた。色 `kShoulderTrailTint〜`(150,215,255)、濃さは0.75倍(もや34・筋173・加算120)。比べた画像 `../EffectTools/MoveWind/DashGame/compare_strand_color_zoom.png`。比べるのに使った一時コード(`-strandcolor`)は消した。x64/Release を作り直した。
  - (11/20)**速度線(SpeedLines)のコードを消した**: `PlayerStateFastRun::RunEffect` / `GetRunEffect` / `kRunEffect`、`AsyncData::DashLinesEffect` とその読み込み・解放。ダッシュ中はいつも光の粒(`DashSparkle`)と肩の風の筋を出す。ファイル(`DashLines.efk`・`DashLines.efkefc`・`MW_SpeedLineV_a.png`・`MW_SpeedLine_a.png`)もごみ箱へ消した。`gen_movewind.ps1` の `line` で線の画像は作り直せる。上の記録の `kRunEffect` の話は今は無い。
  - `PlayerStateFastRun::Enter` で両方再生(タイトルでは出さない)。膜のハンドルは `m_filmHandle`、`UpdateFilm` で毎フレーム位置(今の位置＋このフレームの速度)と向きを合わせ、`Exit` で止める(すぐ消える)。
- 確認: Release(x64)のビルドは通った。**一時コード([TEMP_TRAIL])が `Player.cpp`(Update の最初)・`SceneMain.cpp`(DrawEffekseer3D の後)・`Application.cpp`(二重起動)に残っている**。`-trailtest`(ジャンプ)・`-dashtest`(L3 でダッシュに入れる)で70フレーム撮る。ダッシュはデモステージ(`-stage=1`)で撮った(ステージ1は登場演出があるため)。画像は `../EffectTools/MoveWind/JumpKick_v2/game_jumpkick_v2*.png`・`../EffectTools/MoveWind/DashGame/game_dash_v1.png`。**実際に操作しての確認はまだ**。
- 歩き(Move)からダッシュ(FastRun)に入るのは300F歩き続けるか L3。
- (11/21〜22)ダッシュ中のエフェクトの作り直しを試したが、**元のまま(光の粒 `DashSparkle` ＋肩の風の筋)に戻した**。
  - 試したもの: 入りの白い弧をループにした `DashRunArc`(「疾走感がない」で不採用。作業ファイル `../EffectTools/MoveWind/MoveWind_v1/DashRunArc.efkefc` だけ残し、ゲームの efk は消した)。
  - 案の動くモック30案: `../tools/DashFxIdeas/dash_ideas.html`(A〜F)・`dash_ideas2.html`(1〜12)・`dash_ideas3.html`(13〜24)。どれも採用せず。

### 2026-11-21 敵のCSVのフォルダを整理した
- **これより前のログに出てくる敵のCSVのパスは整理前のもの**(`data/Enemy/〜.csv` / `data/Enemy/Patrol/`)。モデル(mv1)と同じ所に混ざっていたので、`data/Enemy/CSV/` にまとめた。フォルダ名は `Character/Enemy/` のフォルダ名と同じ:
  - `CSV/` 直下: `EnemyStatus.csv`(全種類共通)、`Patrol/PatrolRoute0〜4.csv`
  - `CSV/Swordman/` EnemySwordmanAnim / Attack、`CSV/Gunner/` EnemyGunnerAnim / Attack、`CSV/Bazooka/` EnemyBazookaAnim / Attack
  - `CSV/BossPirate/` BossEnemyPirateAnim / Attack(第一ラウンド)、BossEnemyPirateR1Anim / Attack(第二ラウンド)、BossArmAnim(背中の腕)
  - `CSV/Kingmech/` BossEnemyKingmechAnim / Attack
- ファイル名は変えていない(コメントに出てくる名前はそのまま)。`git mv` で移した。
- パスは `DataManager.cpp` 先頭だけ(種類ごとに並べ直した)。使っていなかった `kBossAnimPath`(`data/Enemy/Boss/BossAnim.csv`、ファイルも無い)は消した。
- **新しい敵を足すときは `data/Enemy/CSV/<種類>/` に置く**。ステージごとの敵配置(`data/Stage/Enemies/`)はステージのデータなのでそのまま。
- MSBuild(Debug x64)でビルドは通り、`-bench=120 -stage=3` で正常終了した(CSVが読めないと assert で止まる)。

### 2026-11-21 LT(必殺技状態に入る)の発動演出
- 参考: NG4 のヤクモの鵺の型(YouTube のコマ送り)。発動は「白い閃光 → 赤いもやの玉 → 画面を横切る赤い斬撃 → 赤黒いとげ」で約1.5秒。会話のモックで「まわりの血を背中に吸い込んで、翼として弾ける」に決めた。
- `data/Effect/Skill/BloodWingActivate.efk`(作業ファイルは同じ名前の .efkefc。DummyBody 入り、**書き出すときは DummyBody を消してから export して、保存はしない**)。BloodWing と同じ座標(原点=翼の付け根、+Z が前、翼は -X 側)・同じ倍率14で再生する。
  - 0〜40F: AbsorbHead(空中の血 40本)・FloorAbsorb(床から浮く血 20本)が Easing(中間点でうねる、EaseIn)で付け根へ吸い込まれる。尾は Track(BloodHit の糸と同じ作り)。InMist(もや)も縮みながら寄る。ChargeCore(もやの玉)が大きくなり、28F〜 ChargePulse で脈打つ。
  - 40F: FlashH / FlashV(白い十字の線、加算)・FlashGlow。42F: BurstChunk(血の塊)・BurstStrand(糸)・BurstMist・BurstFeather(赤黒い羽、PVA で落ちる)。45F〜: Slash(赤い横線4本、`BWA_SlashStreak.png` = 血殺の slash_streak のコピー)。
  - テクスチャ: `Skill/Texture/` に Blood の `BH_Chunk_c / Core_d / Fine_c / Mist_e / Shred_c / Strand_c` をコピーした(Core_d・Fine_c・Shred_c は今は使っていない)。
- 翼(`BloodWing`)が出たあとも細い血の筋を吸い込み続ける `IdleAbsorb` を一度足したが、ユーザーの希望で外した(BloodWing の .efk / .efkefc は git の版に戻した。翼はいままで通り)。
- `BloodWing.efkefc` には DummyBody が入っているが、ゲームの `BloodWing.efk` は DummyBody を消して書き出したものと同じ(確認済み)。書き出し直すときは DummyBody を消してから。
- コード: `AsyncData::BloodWingActivateEffect`(System の LoadCommon で読む)。`Player::StartBloodWingActivate()` を LT で必殺技状態に入るときに呼ぶ。演出を再生して `m_bloodWingDelay` = `kBloodWingActivateDelay`(40F、タイムスケールで減る)。翼はこれが0になってから出す(演出の血が弾けるのに合わせる)。
  - 演出も翼と同じ位置・向きに毎フレーム合わせる(`BloodWingUpdate` の最後で両方のハンドルに設定)。必殺技状態が終わったら演出も止める。
  - `BloodWingUpdate` は1フレームに2回呼ばれるので、`m_bloodWingDelay` は `Player::Update` の1回目の呼び出しの前で減らす。
- 確認: Debug(x64)でビルドは通った。一時コードでデモステージに入って200F目に発動させ、画面を撮って流れ(吸い込み → 閃光 → 爆発・斬撃 → 翼)を確認した(一時コードは消した)。**実際に LT を押しての確認・暗いステージでの見え方・量の調整はまだ**。溜めの玉は体の後ろで少し隠れる。羽は小さく細い棒に見える。

### 2026-11-21 LT2回(専用必殺技 PlayerStateUlt)の構え〜溜めのカメラ・刀が伸びる・血を吸い込む
- **コードの詳しい解説(なぜそうしたか)は `../進捗/note_必殺技の溜め演出(LT2回).md`**。
- 方針(会話で決めた): NG4 のヤクモの真血殺のように見せたいが、**当たった後のカメラ(UltCamera)は今のまま**。作ったのは構え〜溜めだけ。プレイヤーの前から見上げ、血を吸って刀が伸びるのを見せる(会話のモックの「案2」)。
- 流れ(ゲームのフレーム): Start(構え、約19F) → Loop(60F。0〜22F は血を吸い込む、22〜58F で刀が伸びる) → Attack(振り。いつものカメラへ戻る → 当たれば今まで通り UltCamera)。
- **カメラ** `Camera/CameraState/UltChargeCamera.h/.cpp`(`Type::UltChargeCamera` = 31、`CameraStateName::UltChargeCamera`。vcxproj/filters に登録)。値は .cpp 先頭。
  - `PlayerStateUlt::Enter` で切り替え。Enter でプレイヤーの前(`GetTargetVec`)を決め、プレイヤー中心の Slerp 12F で前へ回り込む。
  - 位置は `Player::GetUltBladeRate()`(刀の伸び具合 0〜1)で決める: 伸びる前は正面から右へ15°・距離230・高さ40・注視点の高さ115・画角45°(ローアングル)、伸びきると右へ40°・距離300・高さ75・注視点95(刀の側へ50ずらす)・画角55°。
  - **刀は右後ろの斜め下へ伸びる**(Power_Attack_Loop は逆手で足の後ろへ構えるので、伸びきると刀の先は足元から右へ約160・後ろへ約130・下へ約50。床に少し埋まる)。真正面だと縦に縮んで足に隠れたので、右へ回って横から見ている。
  - Attack に入ったら `StartReturn()`: 18F で PlayerFollowCamera の初期位置(プレイヤーの後ろ)へ、足元を中心に角度・距離・高さで回り込み(体を突き抜けない)、着いたら PlayerFollowCamera。Exit でプレイヤーの前の向きを渡す。振りの23Fで当たるので、当たる前に戻り終わる。
  - 伸び始めに `StartCameraShake(2, 36)`(PlayerStateUlt.cpp 先頭)。小さな手持ちの揺れもある。
- **刀が伸びる** `PlayerWeapon::SetUltBladeRate(0〜1)` / `GetUltBladeRate()`。`SetUltWeapon` は伸び具合を1に戻す。
  - 長い刀(red_katana_ult.mv1)の刀身のメッシュ(2・4番)だけを、鍔を中心に刀の向きへ伸ばして描く(柄はそのまま。`DrawStretchedUlt` でメッシュの表示を切り替えて2回描く)。伸び具合0で通常の刀と同じ長さ(倍率0.265)。`GetBladePos` も伸ばした先を返す。
  - 刀身・鍔の位置は `SetupUltBlade` で自動で調べる。**メッシュの範囲(MV1GetMeshMin/MaxPosition)はフレームの空間なので、フレームの行列(このモデルは回転と×100)を掛けてから比べること**(掛けないと刀身が見つからず、長い刀がそのまま出た)。
  - `ModelShaderManager::DrawModelWithShader` のメッシュごとの描画で、隠したメッシュを飛ばすようにした。
- **血を吸い込むエフェクト** `data/Effect/Blood/UltBloodAbsorb.efk`(作業ファイルは同じ名前の .efkefc。1/20 で作って20倍で再生。`AsyncData::UltBloodAbsorbEffect`、System の LoadCommon で読む)。
  - Stream(None、64本、Easing で中間点を通って原点へ加速)＋ Body(Track。BloodHit の糸と同じ色の付け方)＋ Head(粒)、Core(加算の赤い光が大きくなる、`Texture/UBA_Glow.png`)。床の高さ(根元から下へ約100、半径約400)から出る。
  - `PlayerStateUlt::Enter` で刀の根元(`GetBladePos` の base)に出し、毎フレーム根元に合わせる。約60Fで終わる。
  - Track の幅も20倍になる。最初は太すぎて画面を覆った(今は中央0.22)。
- 確認: Debug・Release(x64)ともビルドは通った。一時コードでデモステージで発動させ、Release で5Fごとに撮って、前から見上げる → 血が集まる → 刀が伸びて横から見える → 後ろへ戻る、を確認した(一時コードは消した)。**実際に LT を2回押しての確認・敵がいる所・暗いステージ・壁ぎわ(カメラが壁に入らないか)はまだ**。
- まだ: 刀が伸びる間に刀身を光らせる(吸い込みが終わった後の後半は刀身が暗く地味)、床に埋まる刀の先、Attack の初めのスロー(0.2)が `stopAnimFrame` 1.58F ですぐ1.0に戻っていてほぼ効いていない件(前から)。
- (追記)血殺の演出中にプレイヤーをカメラの方へ振り向かせる処理(振りの終わり際に `m_targetVec` を反対/カメラの方へ)を試したが、見た目が変だったので**元に戻した**(コードは残していない)。
- (追記)刀が伸びる間に刀身を光らせる処理(刀身に沿った加算の帯＋刀の先の光)も試したが、取りやめて**元に戻した**(コードは残していない)。DrawPolygon3D の帯は背面カリングで片面が消えたので、作り直すなら両面を描くこと。

### 2026-11-22 ボスのHPバー(BossHpUI)
- 案は会話で決めた(A 画面下の横長バー + F 登場・残り少ない・撃破の演出)。イメージは会話のモックアップだけ。
- `UI/BossHpUI.h/.cpp`(UIBase 継承、Front、vcxproj/filters に登録)。`UIManager::InGameInit` の引数に `EnemyManager` を足した(SceneMain から渡す)。**FinisherUI の後に登録**(撃破の演出がトドメの黒帯の上に出るように)。
- ボスの見分け: `EnemyBase::IsBoss()` / `GetBossName()`(仮想、標準は false / "")。**今は `BossEnemyKingmech` だけ true**(名前は仮で「キングメック」)。海賊(R0/R1)は登場予定がないので触っていない。
- 状態: Hidden → Intro(60F。名前がフェードイン、バーが左から伸びる。イベント中は進めない) → Active → Break(40F。HP0 か死亡で、白い斬撃の線が走ってバーが上下に割れて消える)。
  - 赤はすぐ減り、白い所は最後に減ってから30F待ってから追いつく。残り25%以下は赤が点滅。
  - イベント・トドメ・エンディング中は隠す。Break だけはトドメのムービー中も描く(Kingmech は HP0 ですぐトドメに入るため)。
  - 最大HPは `GetStatus().hp`。HP0・死亡のボスは探さないので、倒した後にまた出ることはない。
- 見た目は仮で DrawBoxAA の色の箱(設計解像度で x256・y652・幅768・高さ10、名前は UIFont の22)。値・色は .cpp 先頭。墨の縁の画像に差し替えるのは後で。
- `std::min/max` は Windows のマクロとぶつかるので `(std::min)(...)` と書いている。
- Debug(x64)でビルドは通った。`-bench=240 -stage=3` で起動・終了は正常(ボスまでは行かない)。**ゲームでボスと戦っての確認はまだ**(F4 でボスの手前へ、F2 の Enemy Debug の Finisher で撃破の演出)。

### 2026-11-22 F4 をボスのいないステージ(列車)でも使えるようにした
- `PhaseManager::DebugSkipToBossPrevPhase`: 遷移表に `BossAppear` の行が無ければ `DebugSkipToLastPhase()`(新規)へ。
- `DebugSkipToLastPhase`: 終わり(to=-1)へ進む行の from(列車はフェーズ6 = 最後の敵の群れ F → エンディング)へ、敵を消して `ChangePhase`。プレイヤーは動かさない(最後の行は AllDead でエリアが無いため)。もう最後のフェーズなら何もしない。
- 一時コードで確認(消した): 列車は 1 → 6(2回目は何もしない)、ステージ1は今まで通り 1 → 12(ボスの手前)。Debug(x64)でビルドは通った。

### 2026-11-22 UI フォルダの整理
- **これより前のログに出てくる UI のファイルのパスは整理前のもの**。今の構成:
  - `UI/` 直下: UIBase, UIManager, UIFont, FontManager(全部の UI で使う土台)
  - `UI/HUD/` PlayerHUD, BossHpUI(戦闘中ずっと出るゲージ)
  - `UI/Target/` AssasinTargetUI, PartBrokenKillUI, GuardBreakChanceUI(敵の上に出る入力の合図)
  - `UI/Effect/` KessatsuUI, ScreenBloodUI, FinisherUI, EndingUI(演出の画面効果)
  - `UI/Title/` TitleBackUI, TitleLogoUI, TitleFlashUI, TitlePressUI
  - `UI/Menu/` MenuUI, ResultUI
- 中の include はプロジェクト基準(`"UI/UIBase.h"` `"UI/UIFont.h"`)、自分のヘッダはファイル名だけ。UIManager.cpp・Scene の include、vcxproj/filters のパスも変えた(filters のフィルタ名は今まで通り)。git mv で移したので履歴は追える。
- **新しい UI を足すときもこのフォルダ分けに合わせる**。
- Debug(x64)でビルドは通った。`-bench=120 -stage=3` で起動・終了は正常。

### 2026-11-22 プレイヤーの刀を専用のシェーダーで描く(SwordLook)
- 前は `LitModelPS` で描いていて、マテリアルの発光(0.57)で平らな灰色に見えていた。通常の刀(`katana_blend.mv1`)だけを専用のシェーダーにした。長い刀(red_katana_ult)は今まで通り。
- `Render/Shader/SwordPS.hlsl`(vcxproj では None、b11)。`ModelShaderManager::Init` で BUMPMAP 有り/無しの2つを読む(`GetSwordPixelShader`)。
  - 刀身: 作り物の景色(空・地平線の帯・縦の光の帯)の映り込み＋GGX の光沢＋フレネル。刃先の側に波打つ刃文(白くにごらせ、境目に細い光)。刃先の細い光、根元から先へ走る光(150F ごと)。ステージの明かり・フォグも足す。
  - 柄・鍔: マスク画像(R 金属・G 遮蔽・A なめらかさ)で金属と布を分ける。映り込みは弱め(強いと鍔の金色が銀に見えた)。
  - **刀身の見分け方は UV**: `T_SM_Katana_A` の左の帯(U 0.011〜0.156)が刀身で、**真ん中(U 0.0835)が刃先、両端が峰**(断面の頂点で確かめた。帯の中の細い2本の線は樋)。V は 0.995(根元)〜0.004(切っ先)。値は `SwordLook::LookSettings` の blade〜。
- `Render/SwordLook.h/.cpp`: 法線マップ・マスクはモデルのマテリアルの画像(NrmTex / SpcTex = T_SM_Katana_N / Mask)をそのまま t1 / t2 に付ける(読み込みなし)。平行光・環境光は `CharacterLook::Settings()` と同じ(体と光をそろえる)。血殺中(黒モード)・読めないときは今まで通り `DrawModel`。
  - **斬っている間は光る**: `Player::Draw` で `m_weapon->Draw(m_swordTrail.IsEmitting())`(軌跡を出している区間 = ComboChain の slashStart〜slashEnd)。光は 0.35/F で出て 0.06/F で消える(実フレーム)。刃先・刃文の側が水色に光り、映り込みと走る光が強く・速くなる。
  - F2 の「Sword Look」で色・強さを変えられる(Enable を切ると前の描き方)。
- 確認: Debug(x64)のビルドは通った。fxc で2通りのコンパイルも通った。プレイヤーに刀を持たせたプレビュー(ゲームの ModelShaderManager / SwordLook / CharacterLook をそのままビルド、scratchpad)で前後を比べた(`../EffectTools/SwordTrail/game_shots/sword_shader_before_after.png`)。ステージ1の `-bench` で起動して F2 の窓が出ることは確認。**実際に斬って、ゲームの画面での見え方(明るいステージ・暗いステージ・光の強さ)はまだ**。

### 2026-11-22 敵の打ち上げのダメージアニメ・空中の落下アニメ(Swordman / Gunner / Bazooka)
- **作り方・手順は `../tools/EnemyAnim/README.md`**。Unity の `ninja_motion/Assets/Editor/EnemyAnimTool.cs`(Humanoid の筋肉の値でクリップを作る → SampleScene の敵を書き出す)。
- 足したアニメ: `Enemy_Launch`(key `Launch`。Mixamo の Female Dynamic Pose から。0Fで体が強く二つ折り → ポーズ → 40Fにかけて少しほどけて浮く、ループなし) / 落下(key `AirFall`。最初は自作の `Enemy_AirFall` だったが、下の追記でプレイヤーと同じ `Jump_Combat_Loop_0` に変えた)。
- `data/Enemy/Enemy.mv1`(アニメ 45→47)・`EnemyGun.mv1`(56→58)。メッシュ・マテリアルは前のまま(`tools/EnemyAnim/animmerge`、圧縮なし)。今までのアニメは全部、骨の位置の差 0.08 未満。
  - Swordman の mv1 は Mixamo の9本の名前を付け替えてある(`Falling Back Death`→`Die` など)ので、書き出しで同じ名前にしている(`SkinnedAnimFbxExporter` に `clipNameOverrides` を足した)。
- アニメCSV(Swordman / Gunner / Bazooka)の最後に `Launch` / `AirFall` を足した。
- コード: `CharacterBase::HasAnim(key)`(アニメCSVにその key があるか)。
  - `EnemyHitAir::Enter`: `Launch` があればそれ(無い敵=ボスは今まで通り `Hit`)。ブレンド4F(`kAnimBlendFrame`)。空中コンボで当たるたびに最初から流れる。AirStay の間は最後の姿勢のまま。
  - `EnemyAirFall::Enter`: `AirFall` があればループで流す(ブレンド15F)。無い敵は今まで通りアニメを変えない。歩いて床から落ちたとき(`EnemyBase::ApplyPos`)もこのアニメになる。
- 確認: Debug(x64)でビルドは通った。DxLib で2体とも新しい2本を4方向から撮って形を見た。Debug の `-bench=300 -stage=3` は最後まで動いた。**ゲームで実際に打ち上げて見る確認はまだ**(打ち上げの強さ・落下へのつながり・着地でIdleへ戻るときの見え方)。
- (追記・直した)「めっちゃ変、特に足元」と言われて直した:
  - **足が壊れていた原因**: 筋肉の値だけで作ったクリップには足の目標(`LeftFootT` など)が無いのに、書き出しで足IKを掛けていたので、両足が1点に引っ張られ膝が腰より上に来ていた(Unity の撮影は IK を切っていたので気づかなかった)。
    `SkinnedAnimFbxExporter.UseFootIK`: 目標の無い `.anim` だけ足IKを切る(FBX のクリップは今まで通り)。撮影も同じ決まりにした。
  - 打ち上げ: 元のポーズの足首が強く伸びていた(左0.59・右0.97)のを力の抜けた角度(0.25)にそろえ、膝を少し曲げ、後半に脚が後ろへ流れすぎないようにした。
  - 落下: 自作の `Enemy_AirFall` はやめて、**プレイヤーの JumpDown と同じ `Jump_Combat_Loop_0`**(SwordAnimationPack の Humanoid 版 .anim)。アニメCSVは `AirFall,Jump_Combat_Loop_0`。mv1 の名前も `Jump_Combat_Loop_0`。プレイヤーはループなしで流すが、敵はループ。
  - **DxLibModelViewer の変換は同じ FBX でもときどき壊れる**(骨が 10の13乗 のような値・指先が数cmずれる)。`tools/EnemyAnim/run_all.sh` で毎回前のアニメと比べて、だめなら変換し直す。今回は今までのアニメが全部差 0.08 以下のものを入れた。
  - 最後の確認は DxLib の絵(4方向)とアニメ名の照合だけ。直した後のゲームのビルド・ベンチは回していない(コードは変えていない)。

### 2026-11-22 必殺技の長い刀(red_katana_ult)も専用のシェーダーで描く
- 前は刀身が「平らな黒(峰側、メッシュ4)」と「平らな真っ赤(刃側、メッシュ2。マテリアルの発光 4.7)」で、陰影が全く無かった。
- `Render/Shader/UltSwordPS.hlsl`(vcxproj では None、b12)。`ModelShaderManager` で2通り読む(`GetUltSwordPixelShader`)。
  - 峰側(黒): 赤黒い作り物の景色の映り込み＋光沢の黒い鋼に、切っ先へ流れる赤い血管(ノイズ)。赤い側からのにじみ、ふちの赤い光。
  - 刃側(赤): 流れる血の光(ノイズの筋)、根元から切っ先へ走る脈、心臓の鼓動のような明るさの揺れ。刃先は白く熱く光る。濡れたようなつや。
  - 柄・鍔: テクスチャの色 × 平行光＋環境光(ふつうの光)。
  - **この刀は UV が使えないので、ワールドの位置を刀のフレームの空間に戻して形を求める**(`SwordLook::SetUltConstant` で `MInverse(MV1GetFrameLocalWorldMatrix(モデル, 0))` を渡す)。フレームの空間では z が長さ(根元 -0.29 → 切っ先 -5.26)、y が幅(峰 -0.0208、黒と赤の境目 0.017、刃先 0.058)。値は `SwordLook::UltLookSettings`。
  - 伸ばして描くとき(`DrawStretchedUlt`)は伸ばす前の空間に戻るので、模様も刀と一緒に伸びる。
- `SwordLook`: `LoadUlt(モデル, 刀身のメッシュか)` を追加。刀身のメッシュのうちマテリアルの発光(赤)が1より強いものを刃側、それ以外を峰側とし、メッシュごとに部品の番号を定数バッファで渡す。
  - **`Draw(モデル, isSlashing)` を `Update(isSlashing)`(1フレームに1回)と `Draw(モデル)` に分けた**(伸ばして描くときは2回描くため)。
- `PlayerWeapon`: `m_ultLook` を持ち、長い刀も `m_ultLook.Draw`。**斬っている間と刀身が伸びている間(`m_ultBladeRate < 1`)**に強く光る(血の流れ・脈が速くなり、刃先の熱い所が広がる)。
- F2 の「Sword Look」の下に「Ult Sword」の欄(色・血管・流れる速さ・脈の間隔など)。
- 確認: Debug(x64)のビルドは通った。fxc で2通りのコンパイルも通った。プレビュー(scratchpad)で前後を比べた(`../EffectTools/SwordTrail/game_shots/ult_sword_shader_before_after.png`)。`-bench=300 -stage=3` で起動・終了は正常(長い刀はベンチでは出ない)。**実際に LT2回で出しての見え方(溜めのカメラで伸びるところ・振り)はまだ**。

### 2026-11-23 プレイヤーの登場演出の着地エフェクト(StartLand)
- 会話で5案(衝撃の輪＋土煙 / 閃光＋ひび / 風圧 / ネオンの波紋 / 墨)を動くイメージで比べて、**衝撃の輪＋土煙＋閃光とひび＋煙の尾が広がる**にした。
- `data/Effect/StartMovie/StartLand.efk`(作業ファイルは同じ名前の .efkefc)。Effekseer MCP で作成。**1/20 で作り、ゲームでは20倍で再生**。いちばん長いノードが96F(登場演出のステートは着地から117Fで終わるので、Exit でエフェクトを消しても切れない)。
  - ノード: Scorch(足元の焦げ) / CrackDark(地面のひび、4Fで広がって96F残る) / CrackGlow(ひびが28Fだけオレンジに光る) / Flash(閃光10F) / FlashGround(地面の光) / Ring(細い衝撃の輪、15F) / Sparks(火花22個) / DustDir+Dust(地面を這って外へ広がる土煙28個) / SmokeDir+Smoke(上の煙が押し下げられて広がる12個) / DebrisDir+Debris(破片12個)。
  - 外へ広げるものは「None の親を Y にランダムに回す → 子が +Z へ Easing で動く」形。
  - 画像は `data/Effect/StartMovie/Texture/`。SL_Crack は自作(`../EffectTools/StartLand/gen_crack.ps1 出力.png 7`。BOM 付きで保存)、SL_RingThin は texture_generate、ほかはコピー(SL_Smoke=TE_Smoke、SL_Spark=TE_Spark、SL_Glow=TE_Glow、SL_Scorch=Kingmech の Scorch、SL_Debris=GB_Shard、SL_ShockRing=Kingmech の ShockRing で今は未使用)。Kingmech の ShockRing は内側までぼけていて皿のように見えたので使っていない。
- `PlayerStateStartMovie`: Enter で読み、`Land` で着地点に20倍で再生(`PlayLandEffect`、値は .cpp 先頭の `kLandEffect〜`)、Exit で消す。
  チュートリアルの煙の尾は、着地で `StopEffekseer3DEffect` せず `GetEffekseer3DManager()->StopRoot` にした(出た煙はその場に残って消える)。止め切るのは今まで通り Exit。
- 確認: Release・Debug(x64)のビルドは通った。一時コードで `-bench -stage=3`(ステージ1)と `-stage=4`(チュートリアル)の着地から70Fを撮った(`../EffectTools/StartLand/game_v2.png` / `game_v2_tutorial.png`。一時コードは消した)。
- 気づいたこと(未対応):
  - **着地の瞬間から約7Fは、プレイヤーがまだ浮いて見える**。`HeavyAttackLanding` を0.3倍で流していて、出だしの体が高い所が長く見えるため(本編の空中強攻撃の着地もブレンドは同じ5F)。エフェクトとシェイクは着地のフレームで出る。直すなら着地のアニメを途中のフレームから始める・ブレンドを短くする。
  - チュートリアルの C5(下からのカット)は、着地の瞬間に手前の物で画面がふさがっている(C1〜C6 はステージとの当たり判定をしない)。
  - `[TEMP_TRAIL]` の一時コード(Player.cpp・SceneMain.cpp・Application.cpp)はまだ残っている(今回の撮影にも使った)。

### 2026-11-23 Kingmech の攻撃のエフェクト(ガトリングの爆発・横なぎ・地面パンチ・ダッシュアタック)
- 決めたこと(会話): 地面パンチは叩いた所だけ(前へ走る Wave は作らない)、横なぎは重い風圧の白い弧、ガトリングの爆発は大爆発＋弾の誘爆。
- エフェクト(`data/Effect/Kingmech/`、作業ファイルは同じ名前の .efkefc。**1/20 で作り、ゲームでは20倍**。Effekseer MCP で作成):
  - `GatlingExplode`: MissileExplode のコピーを空中用に(地面のノードを消した)。火球・閃光・衝撃の輪・火花＋`CookOff`(7F後から3〜6Fおきに10回、周り±10の所で小さな爆発)＋`Debris`(金属片24個、`Texture/MetalShard.png` = GB_Shard のコピー)。
  - `GroundPunch`: StartLand のコピーを `Scale`(None、2.2倍)の下に入れたもの。ひびを大きく、破片・土煙を多めに。画像は `Texture/GP_*.png`(StartMovie の SL_*.png のコピー。別フォルダの画像を参照しないように写した)。
  - `SweepWind`: Ring の三日月を走らせる。`Tilt`(None、高さ15、右へ15°上がる)の下に `Arc`(平らな帯)と `Curtain`(縦の幕。横から見ても見える)、地面に `GroundDust`。画像は自作の `Texture/WindStreak.png`(風の筋。scratchpad の gen_wind.ps1 で作った)。
  - `DashTrail`: 土煙と風の筋を37F出し続ける(`WhenCreating` なので、ボスについていかせると後ろに残る)。
  - `DashImpact`: 前への衝撃の輪2枚・閃光・火花・土煙・地面の輪。
- **Effekseer の +Z はゲームでは後ろになる**(Z が反転する。X はそのまま)。上から撮って確かめた。前のある Kingmech のエフェクト(SweepWind・DashTrail・DashImpact)は **-Z を前**にして作ってある。三日月の角度は 0°=+Z、増えると -X 側。
  - 前に作ったエフェクトで「+Z を前」にしているもの(血など)は、ゲームでは向きが逆かもしれない(見ていない)。
- ゲーム:
  - `AsyncData::KingmechGatlingExplodeEffect / SweepWindEffect / GroundPunchEffect / DashTrailEffect / DashImpactEffect`。Kingmech と一緒に読む(`System::LoadEnemy`)。
  - `KingmechGatling::Explode`: 仮のスキル3の閃光をやめて `GatlingExplode` を20倍(`kExplodeEffectScale` 45 → 20)。
  - `BossEnemyKingmech::UpdateAttackEffect()`(Update の最後): 今のステートが `EnemyAttack` のとき、攻撃のアニメのフレームで出す。値は .cpp 先頭の `kSweepEffectFrame` などで、向きはモデルの前(`GetModelFacingRotY`)。
    - 横なぎ(0): 44.5F で足元に `SweepWind`。ゲームで測った腕の動きは 44.5F で振り始め → 47F で前 → 50F で右 → 52F から後ろへ上がる。
    - 地面パンチ(3): 29F で左手(`hand_l`)の真下の地面に `GroundPunch`。
    - ダッシュアタック(4): 攻撃に入ったら `DashTrail` を出して足元についていかせる。22F(判定の始まり)で `DashImpact` を出し、土煙は `StopRoot` で止める(出た分は残る)。中断されたときも止める。
- 確認: Debug・Release(x64)のビルドは通った。一時コードでステージ1のボス戦に飛んで技を出させ、撮影した(一時コードは消した)。爆発・地面パンチの位置、横なぎの風が腕の後を追うこと、ダッシュの土煙が後ろに残り衝撃が前に出ることを見た。**実際に操作しての確認はまだ**(プレイヤーのカメラからの見え方・重さ)。
- 気づいたこと(未対応): **横なぎの攻撃判定(CSV の 48〜56F)は、腕が前を通る(47F)より後**。判定を腕に合わせるなら attackColStart を 45〜46 くらいにする。

### 2026-11-24 ロックオンのレティクル(LockOnReticleUI、ツクモの走査)
- 案は `../tools/ReticleMock/reticle_mock.html`(31案)。ユーザーが「十二 ツクモの走査」(ナビのリコのドローンが敵を調べている、という見せ方)に決めた。
- **前のレティクル(`LockOnCameraState::Draw` の `LockOnRaticle.png`)は、CameraManager::Draw が空なので今は描かれていなかった**。LockOnCameraState の画像の読み込み・Draw はそのまま残っている(使っていない)。
- `UI/Target/LockOnReticleUI.h/.cpp`(UIBase、Front)。`UIManager::InGameInit` で GuardBreakChanceUI の後に登録。vcxproj/filters に登録。画像は使わず、全部 `DrawLineAA` / `DrawCircleAA` と文字で描く。値は .cpp 先頭。
  - 水色の弧3本(右回り)・内の点線(左回り)・上下に動く走査線(加算)・真ん中の赤い角4つと赤い点。たまに3px 横にずれる(グリッチ、157F に2F)。
  - 入り: 1.35倍から10Fで縮みながら回って止まる。赤い角は3F後に1.7倍から6Fで寄る。外れたら8Fで消える(位置は止める)。対象が変わったら入りからやり直す。
  - 位置は体のカプセルの足〜頭の6割の高さ(`kCenterRate`)。大きさは カメラとの距離(500〜5000で 1.0〜0.55倍)× 体の太さ(`sqrt(bodyColRadius / 40)`、1〜2倍)。
  - 最初は横に文字(ドローン名・距離・敵の名前)と引き出し線も出していたが、ユーザーの指示で消した(レティクルだけ)。
  - 出さないとき: ロックオンしていない、血殺中、イベント中、トドメのムービー・エンディング中、ガードブレイクのチャンス中(水色が青い UI と混ざるため)。
- 確認: Debug・Release(x64)のビルドは通った。一時コードでステージ1のスタートに Swordman を出してロックオンさせ、入り〜90F を撮った(一時コードは消した)。**実際に操作しての確認はまだ**(対象の切り替え・遠い敵・ボス・空中の敵での見え方)。

### 2026-11-24 Kingmech のトドメを作り直した(NG4 の龍神党軍将の撃破が参考)
- 参考: NG4 の全ボス戦の動画(YouTube `7Ahlw3zDo0M`、85秒・2480秒の龍神党軍将)。最後の一撃 → 突っ込む → 血殺の止め絵(約0.8秒) → 戻ってもボスは固まって立ったまま(約2秒の「間」) → 血が噴いて倒れる。
- ユーザーの決定: 地上で**必殺技の長い赤い刀**を構え、大きく跳んで、**ボスを斬り抜けて着地した瞬間に血殺** → 縦に真っ二つで終わり(歩き去る所・割れる前の間は無し)。**割れるのは血殺の赤黒の中**(案A。`EnemyCutPS` をそのまま使う)。黒帯は無し。
- 原作(軍将 84秒・戦車 2358秒)の最後の一撃: ボスの近くから**ほぼ真上へ高く跳ぶ → 頂点で刃を振りかぶって一瞬止まる → ボスへ一直線に急降下して斬り抜ける → しゃがんで着地(刃は低く後ろへ振り抜いた形)= 止め絵**。一撃から止め絵まで約1.2秒。**止め絵まではカメラを切り替えず**、プレイヤーを追って見上げ、急降下に合わせて一気に振る。
- **専用モーション `Boss_LeapSlash`(key `BossLeapSlash`)を作って `Player03.mv1` に足した**(97本)。暗殺(Execution_02)の踏み切り → 空中から床への斬り2(振りかぶり・振り下ろし・急降下) → 斬り1の着地。空中の高さはゲームの移動で付ける。作り方は `../tools/PlayerAnim/README.md`(Unity の `Assets/Editor/PlayerAnimTool.cs`)。今の96本は animcmp で変わっていないことを見た(差は前からの `Run_Combat_to_Run` だけ)。
  - Execution_02 だけでは空中で腕を広げて倒れ込む形で、刀を振り下ろす動きが無かった。筋肉の値を手で書いた版は刀の向きが合わなかったので、パックの斬りを借りた。
- `KingmechFinisher` の流れ(実フレーム、定数は .cpp 先頭): Stagger(30F、スロー0.35で膝をつく、最後に白。プレイヤーをボスの前330へ) → Stance(70F = 飛び上がるまでの間。AttackPose で長い刀に持ち替え、45Fで刀身を伸ばす・血を吸い込むエフェクト) → Rise(BossLeapSlash を0.6倍。5Fで踏み切り、12Fまでに頂点(前230・横60・高さ650)へ EaseOut) → Apex(12〜22F、タイムスケール0.8) → Dive(アニメを1.2倍にして、ボスの真横の着地(前80・横380)へ一直線に EaseIn。プレイヤーはボス→着地の向き(ボスに背を向ける)) → Strike(30Fでカメラ②へ切り替え、タイムスケール0.5で着地の斬り) → Kessatsu(35Fの着地で `SetUltStart`、タイムスケール0.02で50F止める) → Split(すぐ `StartCut` して60Fで左右に15°・60。大きいとプレイヤー側の半分がプレイヤーに重なる) → Rest(120F。1/3 に 70 から延ばした) → Finish(リザルトへ)。**着地の後は立ち上がらず、しゃがんだまま**(アニメ46Fで止める。ユーザーの指定)。血殺は最後まで続く(文字・白い爆発も残る)。
- **カメラは揺らさない**(Shake・FovPunch は使わない。ユーザーの指定)。**切り替えは2回だけ**(動画の1分20秒からの原作の軍将に合わせた):
  - カメラ①(Stance〜Dive): プレイヤーの後ろ(前330+380・横110・高さ170)から。位置と画角(50°)は動かさず、Rise からは `BossFinisherCamera::SetFollowTarget` で注視点だけプレイヤーを追う(0.22、急降下は0.4)。
  - カメラ②(Strike〜Rest): 着地したプレイヤーの真横(ボスと反対側)から。**着地の斬り(Strike)はプレイヤーに寄り**(距離230・低い所70。龍神党兵の血殺の画角が参考)、**血殺の止め絵(Kessatsu)で引きにカットで切り替えてボスの全身を入れる**、割れるとき(Split)は引きのまま80Fで60だけ下がる。
    寄り: `kCloseCamDistance` 230・`kCloseCamOut` 40(ボスから離れる向き)・高さ70・注視点の高さ120・注視点はボス(0)〜プレイヤー(1)の0.85。引き: `kWideCamDistance` 1000・Out 150・高さ200・注視点の高さ320・0.55。画角はずっと50°。下がる距離は `kPullBackDistance`。
  - (11/24)前は止め絵も寄りのままで、ボスが画面の端で切れていた(ユーザーが気になった所)。A 奥行き(プレイヤーの後ろ斜めから)・B 見上げて広く(画角72°)・C 止め絵で引き、の3案を撮って比べ、**ユーザーが C を選んだ**。B はボスがまだ切れ、A はボスの背中の機械が少し切れた。
- **血殺の斬撃をボスが切れる線に沿わせた**(11/24): ふつうの血殺の白い斬撃(`KessatsuUI::DrawSlash`、右上へ斜めの3本)は、ボスのトドメでは出さず、`FinisherUI`(Front なので黒いボスより手前)が切れる線に沿って縦に出す。
  - 線の場所: Kessatsu に入ったとき `FinisherScreen::isCutLine / cutTop / cutBottom` に、ボスの中心の縦の線(足元 `kCutLineBottom` -20 〜 `kCutLineTop` 600)を入れる。切る面はこの線を含むので、画面では割れ目に重なる。UI は毎フレーム画面に写すのでカメラについてくる。
  - **原作に寄せて作り直した**(ユーザーの指示で NG4 の軍将の血殺 84.9秒・2479.8秒をコマ送りで見直した): 原作の縦の線は、細い筆の線を2〜3本束ねたもの(太さほぼ一定、かすれで途切れ、少し波打つ)で、**画面の上の端から下の端まで突き抜ける**。止め絵の最初のフレームでもう全部出ていて(上から伸びない)、割れるまで動かない。画面の右端に、かすれた縦の線の束(約10本)。線の上のほうに白い飛沫。右上への大きな白い爆発は無い。
  - 描くもの(`FinisherUI::DrawCut`): `boss_cut_streak.png` を、切れる線の向きのまま画面の上下へはみ出すまで伸ばして1本(太さ0.75)。右端に `boss_edge_streaks.png` を幅270(設計解像度)・画面の高さいっぱい。どちらも止め絵の最初から出し、血殺が終わったら15Fで消える。切れる線は出すたびに上下反転をランダムにする。値は `FinisherUI.cpp` 先頭。
  - 画像(白でアルファが形)は `../tools/BloodDecalGen/MakeBossCutStreak.ps1`(BOM 付き)で2枚とも作る。`boss_cut_streak.png`(2048×96): 太い線1本＋そばの細い線2本。線ごとに太さ・波・まれな途切れ、毛の跡(幅方向に18本の毛の絵の具の量を決め、かすれ具合を上回る毛だけ残す)。`boss_edge_streaks.png`(400×1024): **ボスの切れる線(`BuildCut`)を11本複製して縦に並べたもの**(`MakeEdgeFromCut`)。
    - 線の太さは右ほど太い(上の端で28〜88px)。下の端は上の1.6〜2.6倍で、太くなり方(累乗)と途中のむらは線ごとに不規則。上は画面の外で見切れ、上が右・下が左へ約4°傾ける。線ごとに使う部分をずらし、半分は左右反転。
    - かすれは原作に合わせて、切れる線を線の長さの向きに長くぼかしてから白黒をくっきり分ける(細かい毛のすじは埋まり、縦に長い黒いすじだけ残る)。
  - 右端の線は11/25にユーザーと何度も作り直した(原作 84.95秒・85.5秒・2480秒の右端を拡大して見比べた): 線を重ねる(細かすぎ・よれ・ただ重ねただけに見える)→ 太い筆5回(だいぶ悪い)→ 1筆の幅に毛のかたまりを並べる(枝分かれ・不規則に太く)→ **切れる線を複製(採用)**。原作の右端の線は、上が細くとがって下ほど太く、右ほど太く詰まり、上が右・下が左へ少し傾く。前の作り(`MakeEdge`、1筆の版)はスクリプトに残してある。
  - 白い爆発: ボスのときは `KessatsuUI` で0.45倍(`kBurstBossCutRate`)、位置は切れる線の上のほう(足元+480、`kCutBurstHeight`)。
  - `KessatsuUI` は血殺が始まったときに `isCutLine` を見て、立っていれば斜めの3本を出さず、白い爆発を小さくする(`m_isBossCut`)。文字・ビネットはそのまま。
  - 一時コードでデモステージで撮った(消した)。止め絵の最初の約10Fはカメラが寄りから引きへ動くので、線もそれについて動く。右端の線の束が「血」の字の右の端に少し重なる(原作は文字が左)。
  - 最初の版(`slash_streak.png` を縦に3本＋芯が4Fで上から伸びる)は原作と違ったのでやめた。
- (追記)着地を `End_02`(刀を前に出してしゃがむ)にして、しゃがみの間だけ右手首・腕の筋肉を足して刃を地面に沿わせる版も作ったが、**ユーザーの判断で End_01 に戻した**(コード・`PlayerAnimTool.cs`・`Player03.mv1` とも)。その版の mv1 は scratchpad の `viewer/Player03_end02.mv1` にだけある。
  - 戻した `Player03.mv1` は End_02 を入れる直前のもの(下の 11/24 の左脚の直しが入った版、97本)。animcmp で `Jump_Combat_Start_F_0` / `Jump_Combat_Loop_0` / `Hit_Combat_F` が壊れていないことを見た。
  - Unity の `Boss_LeapSlash.anim` も End_01 で作り直した(`PlayerAnimTool.MakeAndExportLeap` をバッチで実行)。**`Boss_LeapSlash` をまた作り直すときは、ビューアの `SaveAnimKey16bit=0` を忘れない**(scratchpad のビューアのコピーは `=1` のまま)。
  - 刃の向きを筋肉で足すときの分かったこと: `Right Hand Down-Up` を + にすると刃が寝る、`Right Arm Down-Up` を − にすると刃先が床へ向く。候補をいくつか作って刀を持たせて並べて撮る(`swordall` の7・8番目の引数でフレームの範囲)のが早かった。
- 斬る面はカメラ②の見る向きと上を含む面(画面の左右に割れる)。血はボス→着地の向きに噴く。
- 長い刀: `PlayerStateBossFinisher::SetUltSword / SetUltBladeRate`(Exit で元の刀に戻す)。向きだけ変える `SetFront`、位置の `GetPos`。
- 割れ方: `BossEnemyKingmech::DrawFinisherHalf(sign)` で同じモデルを2回描く。面はボス→プレイヤーの向きを含む縦の面(法線=横)。半分ごとに、足元の切り口から `kFinisherPivotOffset`(120)外の点を軸にして、上が外へ倒れる向きに回す(回す向きは上のベクトルで確かめて決める)。面も同じ行列で動かす。**切ったモデルは作っていない**。
- ガトリング: 腕に付いていればボスのメッシュなので一緒に割れる。付いていなければ `ResetForFinisher` で消す。投げて胸に刺す処理(`ThrowAndStick` / `Phase::Stuck`)は消した。
- `FinisherUI` は白いフラッシュだけにした(黒帯・斬撃の線と `FinisherScreen::slashRate` を消した)。`PlayerStateBossFinisher::PlayAnim` に `startFrame` を足した(しゃがみから立ち上がる所で使う)。
- 先のフェーズがあるとき(リザルトへ行かないとき)は、Done でボスを消して(`HideForFinisher`)血殺を終える。
- 確認: Debug・Release(x64)のビルドは通った。一時コードでデモステージにボスを出して `StartFinisher` を呼び、6Fごとに撮った(一時コードは消した)。**実際に倒しての確認はまだ**(本当のボス戦の闘技場でのカメラ・壁の写り込み(前710・横600・高さ650まで使う)、頂点で背景が空だけになる見え方、ガトリングが付いているときの割れ方、最後の一撃が血殺だったとき、血殺の文字が割れる所に重なる見え方)。
- 動画の撮り方(一時コード): デモステージ(`-bench=1300 -stage=1`)でプレイヤーの前800にボスを出し、`StartFinisher` の少し前から毎フレーム `SaveDrawScreenToJPEG` → ffmpeg(`-framerate 60`)。ステージ1(`-stage=3`)で Enemies003.csv のボスの座標(0,-1170,31500)に出してプレイヤーを移したら、何も無い暗い所でプレイヤーが空中で止まったので使えなかった(座標の対応が違うらしい。調べていない)。

### 2026-11-24 登場演出のジャンプで左脚が伸びていた(Player03.mv1 を作り直した)
- 症状: ステージ1の登場演出で踏み切った直後、刀のような黒と赤の長い物が画面の外まで伸びていた。正体は左脚(`calf_l` から下)。
- 原因: `Boss_LeapSlash` を足すために作り直した `Player03.mv1` で、`Jump_Combat_Start_F_0`(JumpUp)・`Jump_Combat_Loop_0`・`Hit_Combat_F` の `calf_l` の位置が 10³¹ になっていた。普通のジャンプ・正面からの被弾でも起きていた。
  Unity から書き出した FBX は正常(Blender で確認)。**ビューアで FBX を mv1 にするときの `SaveAnimKey16bit=1`(キーを16ビットに縮める)で壊れていた**。
- 直し方: ビューアの `Setting.ini` を `SaveAnimKey16bit=0` にして同じ FBX を変換し直し、`animmerge` で今の `Player03.mv1` のメッシュと合わせて保存した(animmerge の保存は16ビットのまま。これなら壊れなかった)。手順は `../tools/PlayerAnim/README.md` の手順4に書いた。
  - 直した3本は前の mv1(git の HEAD)と差 0.03 以下。ほかの94本(`Boss_LeapSlash` を含む)は直す前の mv1 と差が最大 0.17(指先)、長さは同じ。メッシュ・マテリアル・三角形の数(65097)も同じ。ファイルは 3.9MB → 4.1MB。
  - .x を通して3本だけ差し替える方法も試したが、キーが行列になって全部のアニメが1フレーム短くなり、骨が縮んだので使っていない。
- 確認: 一時コードで登場演出(`-bench -stage=3`)を4Fごとに撮って、伸びなくなったことを見た(一時コードは消した)。**実際に操作してのジャンプ・被弾はまだ見ていない**。

### 2026-11-24 チェックポイントのエフェクト(CheckpointIdle / CheckpointActivate。ゲームへの組み込みはまだ)
- リスポーンを「チェックポイントを置く形」にする準備。チェックポイントは**次の目的地の目印も兼ねる**(遠くから見える光の柱)。
- デザインはモック `../tools/CheckpointMock/checkpoint_mock.html` で決めた: **D 柱＋鬼火＋紋**、文字は **D-2 鬼火の上に浮かぶ「CHECKPOINT」**(いつもカメラを向く)、色は**白銀＋薄い青**、踏んだら**消える**(次のチェックポイントが目的地として出る想定)。
- 書き出し: `data/Effect/Checkpoint/CheckpointIdle.efk`(待機・ずっと出しっぱなし)と `CheckpointActivate.efk`(踏んだ瞬間・約80F)。テクスチャは `data/Effect/Checkpoint/Texture/CP_*.png`。
  - 元データ: `../EffectTools/Checkpoint/Checkpoint_v1/*.efkefc`(大きさを見るための人型 `Dummy` 入り。書き出すときは消して書き出し → 元に戻す)。テクスチャは `../EffectTools/Checkpoint/gen_checkpoint_tex.ps1` で作る(BOM 付きで保存)。確認の画像も同じフォルダ。
- **1/20 で作った。ゲームでは20倍で再生**(足元の紋の半径 5 → 100cm、鬼火の高さ 6 → 120cm、文字 10.5 → 210cm、柱の上の端 80 → 16m)。原点 = チェックポイントの床の中心。
- 待機(Idle): 足元の紋(外の輪・切れた輪・手裏剣が別々の速さで回る)、床の光、浮かぶ光の粒、鬼火(胸の高さ)、鬼火の上から空へ伸びる光の柱と上る筋、「CHECKPOINT」の文字。
  - 出しっぱなしの部分の寿命は 100000F(約28分)。**それより長く置くと消える**ので、ゲーム側で再生が終わったら出し直すこと。
- 起動(Activate): 待機の部分を同じ位置で出して消していく＋閃光・柱が太く光って細くなる・輪が2つ広がる・火花・上る筋・鬼火がはじけて胸の高さ(0,5,0 → 100cm)に集まって光る・文字が少し大きくなって上へ消える。
  - 使い方の想定: 踏んだら Idle を止めて、同じ位置で Activate を再生する(切り替えの継ぎ目が見えないように、Activate の0F目は Idle と同じ見た目から始まる)。
- **ゲームでの見え方はまだ見ていない**(エディタで 1/20 の大きさで、近く・45°・真上・遠く(220=44m)を見ただけ)。真上から見ると文字が紋に重なる(ゲームのカメラでは真上にならないので放置)。
- **次にやること(家で、ユーザーが実装)**: リスポーンを今までの案(`../進捗/note_リスポーンの実装手順.md` の「落下 → 最後に安全に着地した場所 / HP0 → フェーズの開始地点」)から、**チェックポイントを置く形**に変える。
  - チェックポイントのエリア(踏んだら起動する範囲)を置くデータと、起動したら Idle を止めて Activate を再生する処理。死んだら最後に起動したチェックポイントに戻す。
  - **次の目的地の案内もチェックポイントを見る**ようにする(まだ起動していない次のチェックポイントが目的地。今までの「案内の点とは別のデータにする」の方針は変わる)。

### 2026-11-24 死亡演出のデザインを決めた(彼岸花が咲いて「死」→ 鬼火から復帰。ゲームへの組み込みはまだ)
- 16案を絵コンテで比べて決めた。決まった形はモック `../tools/DeathMock/death_mock.html`(`#t=フレーム` を付けるとそのフレームで止まる)。
- **HPが0のとき(約165F)**: 0F 被弾(赤く光って止まる)→ 6F 倒れる・**赤以外の色が抜ける**(マフラーの赤も残す)→ 38F 倒れた体のまわりに**彼岸花が咲く**(真ん中から外へ順に)→ 92F 花びらが舞う → 100F **赤い筆の「死」**が出て、108F から垂れが伸びる(28F)→ 138F 暗転。
- **復帰(約105F)**: チェックポイントで鬼火が集まって姿が現れ、刀を払って構え直す(チェックポイントのエフェクトと合わせる)。
- 落下死の演出はまだ決めていない(案: 煙玉で安全な場所に戻す)。2回目以降は短くする・最後の一撃は必ず見せる、も会話で出た。
- 「死」の画像: `data/UI/Death/shi.png`(字・ふちのにじみ・飛沫)/ `shi_drip.png`(垂れだけ。同じ 512px)。色は焼き込み(200,24,40)。
  - 垂れは画像の上から **322px** より下だけにある。ゲームでは `DrawRectGraph` などで上から少しずつ見せると伸びて見える。字の下の端は 392px。
  - 作り直しは `../tools/DeathTextGen/MakeDeathText.ps1`(Illustrator。書体は KSO黒龍爽、jsx・ps1 は BOM 付き)。垂れの本数・長さは jsx の `DRIP_*`。値を変えたら上の 322px も変わる(実行結果の `dripTopY`)。
- ゲームで要るもの: 赤だけを残す色変え(`StageColorGrade` に足す)、彼岸花(Effekseer)、「死」の表示と垂れ。
- 「死」の墨の入れ方は **A 墨の飛沫**(字の後ろに墨が飛び散る)に決めた。jsx の `GAME_STYLE = "blot"` で作り直した(垂れの始まりは 322px のまま)。比べた画像は `../tools/DeathTextGen/out/_ink.png`。
- 画面に墨がにじむ演出は、ふちから水に落とした墨のように渦を巻いて広がる形を試作した(会話の中の絵コンテだけ。ノイズでゆがめたふちをしきい値で広げるシェーダー)。採用するかはまだ決めていない。

### 2026-11-24 ゲームオーバーシーン(GameOverScene)
- `Scene/GameOverScene.h/.cpp`(vcxproj/filters に登録)。作りはほかのシーンと同じ(FadeIn / Normal / FadeOut の関数ポインタ)。**ポーズと同じく SceneMain の上に PushScene で積む**(下のゲームは止まったまま描かれる)。
- 積むのは `SceneMain::NormalUpdate` の最後のほう(エフェクトの更新の後)で `m_player->GetIsDead()` のとき。HPの死亡は死亡アニメが終わってから、落下死はすぐ立つ。
- 中身(実フレーム、値は .cpp 先頭): 40F で下を暗くして墨のビネット(`bloodUI/ink_vignette.png`)→ 16F から「死」が1.3倍から縮んで出る(14F)→ 40F から垂れが伸びる(28F)→ 84F で「A タイトルへ」が出て A を受け付ける → 30F で暗転して `ResetScene<TitleScene>`(SceneMain ごと消える)。
- 入力: 下の SceneMain は Update されないので自分で `Input::Update`。イベント中に死んで入力が止まったままにならないよう `SetInputBlocked(false)` も呼ぶ。
- 今はタイトルに戻るだけ。彼岸花・赤だけ残す色変え・鬼火の復帰はまだ。
- Debug(x64)でビルドは通った。一時コードで列車ステージに出して画面を撮った(一時コードは消した)。**実際に死んでの確認はまだ**(HPの死亡・落下死・イベント中の死亡)。
- 確認のときの注意: ゲームを起動したままだと、DxLib の二重起動の防止で2つ目はすぐ終わる(終了コード -1)。

### 2026-11-24 ポーズ画面をステージセレクトと同じデザインにした(C案「左に寄せる」)
- 案のモックアップ: `../tools/PauseMock/pause_mock.html`(A 全面 / B 赤黒に透かす / C 左に寄せる)。**C に決定**。ゲームで撮った画面は `../tools/PauseMock/game_pause.png`。
- `UI/Menu/PauseUI.h/.cpp`(新規、vcxproj/filters に登録)。**MenuUI を継承**して枠・選択の帯・一覧の描き方をそのまま使う。
  - 左: タイトル「ポーズ」(一覧の上だけに線)・一覧(セレクトの左のパネルと同じ位置)・一覧の下に項目の説明。右上: 任務の記録(ステージ名・経過・撃破)。下: A 決定 / B 戻る / ↑↓ 選択。
  - 後ろ: 左ほど濃い黒のグラデーション(頂点の色で4点。右はゲームが見える)＋左だけにドットの雨と格子。パネルの中にも暗い板(`kListFillAlpha`)。
  - 開く演出: 0.2秒。背景が6Fで暗くなり、タイトル → 一覧(左から) → 記録(右から) → ボタン説明の順にちらつきながら出る(`ApplyOpen`)。閉じるのはすぐ。
- MenuUI の変更(セレクトの見た目は変わらない): Init/Update/Draw・デストラクタを virtual に、private を protected に。`DrawTitle(x1, x2)`、見出しと線の `DrawHeaderLine`、`DrawFadeLine`、出てくる演出用の `m_alpha`(`Alpha()` でブレンドの値に掛ける)と `m_offsetX`(`ToScreenX` に足す)。
- `PauseScene`: `PauseScene(controller, PauseUI::Record)` に変更。SceneMain の Start のところで記録を詰めて渡す(経過は `ResultRecorder::GetClearFrame()` を足した、撃破は `EnemyManager::GetTotalKillCount()`)。**B でもゲームに戻る**ようにした。項目は今までの4つ(最後は「ステージセレクトへ」に短くした)。
- 死亡数はまだ数えていない(`ResultData::deathCount` が仮)ので記録には出していない。
- 確認: Debug(x64)でビルド、`-bench=6000 -stage=4` で起動して P キーで開き、↓で選択が動く・P で閉じるのを画面で確認。セレクト画面は撮っていない(変えたのは同じ値になるところだけ)。
- DxLib の游明朝はモック(canvas)より大きく描かれる。項目名はおよそ9文字、記録の値は7文字までなら枠に収まる。

### 2026-11-24 ポーズするとカメラの縦の角度が反転していた(各カメラの Exit の符号)
- 原因: ポーズを開くとき SceneMain が今のカメラの `Exit()` を呼ぶ(フォトモードの準備)。`Exit()` は `m_angleV = atan2f(toTarget.y, 水平距離)`(toTarget はカメラ→注視点)で角度を出し直すが、これは「視線が上を向くとプラス」。`FixCameraPos()`・フォトカメラ・`BossPartThrowCamera`・`PlayerStartMovieTurnCamera` は「カメラが上にいるとプラス」なので、見下ろしていた +18° が -18° になり、戻ると下から見上げていた(もう一度ポーズすると元に戻る)。
- 直した: `Exit()` で角度を出し直している19個のカメラ(`Camera/CameraState/` の下)を全部 `atan2f(-toTarget.y, horizontalDist)` にした。H はもとから合っていた。
- ほかのカメラへの影響: 切り替えで渡る `data.angleV` を位置決めに使っているカメラは無い(追従カメラはふつうの切り替えで `kAngleH` に上書き、ほかは受け取って次の Exit で出し直すだけか、自分の `kAngleV` に置き換える)。値が変わるのは「追従カメラ自身の角度」「フォトカメラの最初の角度」「ImGui の Angle V の表示」。
- 確認: `-bench=6000 -stage=4` で P を押して開いて閉じ、前後の画面が同じになった(直す前は見上げる画面になっていた)。**暗殺の後に上書きの遷移で追従カメラに戻るとき・フォトモードに入った直後の向きはまだ見ていない**(どちらも今まで反転していたはずで、直る方向)。
- 残り: `Exit()` は追いかけている途中の位置(`m_pos`・`m_target`)から出すので、演出から戻るブレンド中にポーズすると、その途中の角度になる(上下は入れ替わらない)。

### 2026-11-24 ポーズのフォトモード・ステージ編集を裏コマンドで出す
- ふだんのポーズの項目は「ゲームに戻る」「ステージセレクトへ」の2つだけ。**ポーズ中に L3+R3 の同時押し**(キーボードは T+Y)でフォトモード・ステージ編集が出る。一度出したら**ゲームを閉じるまで出たまま**(`PauseScene::s_isDebugItemOpen`。ステージをやり直しても残る)。
- `PauseScene` は今出している項目を `std::vector<MenuItem> m_items` に持つ(カーソルはその番号)。`RebuildItems()` で作り直し、カーソルは同じ項目に残す。`Decide(MenuItem)` は項目を受け取る形にした。
- フォトモード・ステージ編集に入れるのはポーズの項目だけ(ほかに `SetPhotoMode(true)` を呼ぶ所は無い)。
- 確認: `-bench=6000 -stage=4` でポーズ → 2項目、T+Y → 4項目、閉じて開き直しても4項目、を画面で確認。パッドの L3+R3 はまだ試していない。

### 2026-11-24 チェックポイントの位置の CSV と読み込み(踏む・戻すなどの処理はまだ。ユーザーが実装)
- **読み込み**: `Stage/Phase/CheckpointData.h`(`CheckpointData`: name / position / rotYDeg / phase、vcxproj/filters に登録)。`DataManager::LoadCheckpoints(番号)`(無ければ空)/ `GetCheckpoints()` / `GetCheckpointFilePath`。PhaseAreas と同じ書き方。`SceneMain` の `LoadPhaseAreas` の次で読む(敵配置のあるステージだけ)。
  - 一時コードでステージ1・列車とも全行が読めたことを確認した(消した)。Debug x64 でビルドは通った。
  - (追記)読むのは `SceneMain` の PhaseAreaEditor を作った後に移した(**全ステージで毎回読む**。前のステージのが残らないように)。
- **列 `radius` を足した**(踏んだら起動する範囲の半径・水平、省略で150)。今は全部150。
- **エディタ `Stage/Phase/CheckpointEditor`**(PhaseAreaEditor と同じ作り): ステージ編集モード(ポーズの裏コマンド → ステージ編集)で「Checkpoint Editor」の窓が出る。
  - Load / Save(`DataManager::SaveCheckpoints`。**保存するとコメント行は消えて見出しの行だけになる**)、Undo / Redo(Ctrl+Z/Y)、追加(カメラの注視点・プレイヤーの足元。既定で床に下ろす、フェーズは最後の続き)、上下の並べ替え・複製・削除。
  - 選んだ物: 名前・フェーズ・位置(注視点へ・プレイヤーへ・床に下ろす)・半径・向き(±15/90、カメラの向きに合わせる)・**Warp Player Here**(プレイヤーをそこへ飛ばす)。
  - 描画: 半径の筒(高さ2m)・向きの矢印・名前とフェーズ。薄い青、選択中は白、プレイヤーが中(水平は半径・高さは±3m、表示だけの判定)なら赤。
  - (11/24 後で変更)エディタは **CheckpointManager のデータを直接編集**する(毎フレーム写して編集し、変わったら `SetCheckpoints`)。一覧に `done` / `NEXT`、線の色は 踏んだ物=灰・次=薄い青・その先=濃い青。
- **`Battle/CheckpointManager`**(SceneMain が持つ。`LoadCheckpoints` の後に `Init(m_player)`、`m_phaseManager->Update()` の次に `Update()`):
  - **エフェクトは「次の1つ」だけ**出す(`m_lastIndex + 1`)。`AsyncData::CheckpointIdleEffect` / `CheckpointActivateEffect`(System で読む)を `EffectManager::Play(..., rotY, 20.0f)`。Idle は再生が終わっていたら出し直す(寿命約28分)。
  - **踏んだ判定**: 水平の距離が `radius` 以内・高さの差が ±3m。まだ踏んでいない物を全部見る(次より先も。飛ばしたらそこまで全部起動済み)。踏んだら Idle を止めて同じ位置で Activate を1回、`m_lastIndex` を更新。
  - **始まったときに中にいる物は演出なしで起動済み**(スタートの CP_Start / CP_Car1)。
  - `GetLastCheckpoint()`(無ければ nullptr)/ `GetLastIndex()` / `GetNextIndex()` / `IsActivated(i)` / `IsPlayerInside(i)`。**戻す処理(リスポーン)・案内はまだ**(ユーザーが実装。戻す場所は `GetLastCheckpoint()`)。
  - デストラクタで Idle を止める。
  - 確認(一時コード、消した): ステージ1で始まった時 last=0・next=1、Pylon1 の手前で Idle(柱・鬼火・文字)が見える、ワープで踏むと last=1 になり Activate が出て消える。**列車は起動して終わるのを見ただけ**。実際に歩いて踏む確認はまだ。
  - 確認: 一時コードでステージ編集モードにして窓と一覧(ステージ1の7個)、ふだんのカメラで筒・名前・矢印が出てプレイヤーが中で赤になるのを見た(消した)。**ボタンを実際に押す確認はまだ**。
- 置き方(会話で決めた): **戦闘ごとに1つ**(移動のフェーズには置かない)。HP0 → 最後に踏んだチェックポイントに戻して今のフェーズをやり直す。落下は前の案どおり最後に安全に着地した場所に戻す案(まだ決めていない)。
- `data/Stage/Checkpoints/Stage%03d.csv`(番号は enemySpawnNumber)。列: `name,posX,posY,posZ,rotYDeg,phase,radius`(pos = 床の真ん中 = エフェクトの原点、rotYDeg = 戻ったときに向く方向(0で+Z、エリアと同じ sin/cos)、phase = ここから始まる戦闘のフェーズ)。`#` の行はコメント。UTF-8・CRLF。
- ステージ1(Stage005、7か所): スタート(0,0,0) と、戦闘を始める EnterArea のエリア(Pylon1 / Holo / Industrial / Room / Valley / Boss)と同じ x・z。踏む＝エリアに入る、にまとめられる。Room は幅2.5mの通路、Holo は8m上に天井がある(柱が天井を抜ける)。
- 列車(Stage004、6か所): 各車両の頭。z = 0 / 2250 / 4600(3両目の扉の中)/ 10500(4両目の屋根、y602)/ 17450(5両目の扉の中)/ 21450。列車は全滅で次のフェーズが始まるので、次のチェックポイントを踏む前に死ぬと1つ前に戻る(フェーズは今のをやり直し)。
- 高さは `../tools/GateModel/probe_gap.exe` で当たり判定の床を測った(列車は z -150〜23400 が床。車両の間のすき間も床がある)。**ゲームの中での見え方はまだ見ていない**。

### 2026-11-24 HPが低いときに画面の端から墨がにじむ(LowHpInkUI)
- 案は `../tools/LowHpMock/lowhp_mock.html` の3「縁から墨がにじむ」。モックより弱め(墨の届く位置・濃さ・赤いにじみを下げた)。
- `UI/Effect/LowHpInkUI.h/.cpp`(UIBase 継承、Front)。`UIManager::InGameInit` で **KessatsuUI の次・ScreenBloodUI より前**に登録しているので、3D とエフェクトの後、ほかのUI・HUDより先に描く(HUD は墨がかからない)。vcxproj/filters に登録。
- シェーダー `Render/Shader/LowHpInkPS.hlsl`(BOM なし、b10)。画面全体に `DrawPrimitive2DToShader` で2回描く: 乗算(`DX_BLENDMODE_MUL`。境目を赤黒く・墨の分だけ暗く)→ 加算(`DX_BLENDMODE_PMA_ADD`。赤のにじみと墨の色)。画面を読み戻さないので、3Dの描く順番は変えていない。墨が届かない真ん中は discard。パスごとに定数バッファを分けている。
  - 墨の形: 中心0・四隅1の距離 ＋ 2つの fbm ノイズ(ゆっくり流れる)。効き具合で墨の位置が `kStartEdge`(1.10)→`kMaxEdge`(0.66)へ迫る。値は .hlsl 先頭。
- かかり方(.cpp 先頭): HP 30%(`kStartHpRate`)より下で効き始め、5%(`kMaxHpRate`)で最大。効き具合は目標へ 0.08/F(強くなる)・0.04/F(回復で引く)で寄る。心拍は 72→150bpm(ドクン・ドクンの2つの山)で墨が少し押し寄せる。時間は実フレーム。
- 出さないとき: HP0(死亡演出と重ねない)、トドメのムービー・エンディング・イベント中(登場演出も)。
- 確認: Debug(x64)のビルド・リンクは通った。Release はコンパイルは通ったが、exe が起動中でリンクできなかった。一時コード(HPを上書きして撮る、消した)でステージ1を撮った: HP20% は四隅がうっすら、HP8% は端から墨と赤いにじみ(画像は `Log/lowhp_20_560.png` / `lowhp_8_560.png`。HUD を描く前に撮ったので HUD は写っていない)。**実際に被弾して減らす・回復して引く・心拍の動きはまだ見ていない**。

### 2026-11-25 アイテムで回復したときのエフェクト(HealSpiral・L「筆の螺旋」、ゲームへの組み込みはまだ)
- 回復はアイテムを使う想定(仕組みはまだ無い)。デザインはモック `../tools/HealMock/heal_mock.html` で決めた: A〜H の8案 → A・C の方向に絞って I〜M を足し、**L 筆の螺旋**・色は**翡翠(薄い緑)**に決定。
  - 流れ(約72F): 足元に筆の円相を描く(0〜11F)→ 2本の筆の帯が体を巻いて頭まで昇る(〜30F)→ 頭の上がふっと光る(28F〜)→ 粒が立ちのぼり、円相が消える(〜72F)。
- 書き出し: `data/Effect/Heal/HealSpiral.efk`(テクスチャは `data/Effect/Heal/Texture/HE_*.png`)。**1/20 で作った。ゲームでは20倍で再生**(チェックポイントと同じ。円相の半径 3 → 60cm、帯が届く高さ 9.2 → 184cm)。原点 = プレイヤーの足元。
  - 元データ: `../EffectTools/Heal/Heal_v1/HealSpiral.efkefc`(大きさを見る人型 `Dummy` 入り。**書き出すときは Dummy を消して書き出し → 元に戻す**)。テクスチャは `../EffectTools/Heal/gen_heal_tex.ps1` で作る(BOM 付き)。
  - ノード: `Enso`(足元に寝かせた円相。`HE_EnsoRamp.png` を AlphaTexture にして AlphaCutoff(FourPointInterpolation 0.99→0.62→0、5F+6F)で描いていく順に見せる。切れ目の白い光は Edge)、`Spin`/`Spin2`(None、18°/F で回る。Spin2 は 180° ずらし)→ `Head`(Easing で半径 3.7→2.1・高さ 0.2→9.2 を30Fで)→ `Trail`(Track、毎フレーム生成・WhenCreating、寿命18F、`HE_Brush.png`)、`Motes`(立ちのぼる粒)、`Plus`(16F〜、体の上の方(高さ 5〜10 = 1〜2m)に＋の光が26個出て昇る。`HE_Plus.png`。回復の記号として足した。モックの粒の形の案の4)、`HeadFlash`(28F〜頭の上の光)、`GroundGlow`(足元のにじみ)。
- モックにあった「体がふっと光る」は Effekseer ではできないので入れていない(やるならゲーム側でプレイヤーの描画に足す)。
- **ゲームでの見え方はまだ見ていない**(エディタで暗い背景・後ろ上から見ただけ)。プレイヤーに付いて動かすか(毎フレーム位置を合わせる)、その場に残すかもまだ決めていない。

### 2026-11-25 ロックオンを右スティック押し込み(R3)に、RB を回復に
- `LockOnManager::Update` のロックオン/解除を `IsTriggered("RB")` → `IsTriggered("R3")`(キーボードは E → Y)。R3 はポーズ中の L3+R3(裏コマンド)にも使うが、ポーズ中はゲームが止まっているので重ならない。
- **回復(仮)**: `Player::Update` の LT の処理の後で `IsTriggered("RB")` → `Player::Heal()`。最大HPの40%(`kHealRate`、.cpp 先頭)を足す。HP0・満タンのときは使わない。**回数は今は無制限**(アイテムの個数・HUD・リザルトの itemUseCount はまだ)。
  - エフェクト: `AsyncData::HealEffect`(`data/Effect/Heal/HealSpiral.efk`、System の LoadCommon で読む)を20倍(`kHealEffectScale`)で再生し、`HealEffectUpdate()` で毎フレーム足元(`m_rb.m_pos`)に合わせる。続けて押すと出し直す。
- 確認: Debug(x64)のビルドは通った。**ゲームで RB・R3 を押しての確認はまだ**(エフェクトの大きさ・足元の高さ、攻撃中にも押せてしまうことも含めて)。操作説明の画像(`../tools/ControlGuideGen/MakeControlGuide.ps1` の「RB ロックオン」)もまだ直していない。

### 2026-11-25 列車ステージのエンディングをスキップできるようにした
- `TunnelEnding::UpdateSkip`: **Y(キーボードは C)を60F長押し**で飛ばす。離すとゲージは3倍の速さで戻る。イベント中は入力が止まるので `IsRealPressed` で見る。
  - 飛ばせるのは出口が近づき始めてから(`Approach`〜)、落ちて暗転し始める(`Jump` の `kJumpBlackStart`)まで。倒した余韻(`Wait`、血殺中など)は飛ばせない。
  - 飛ばしたら(`StartSkip`): 入力を止め、ミサイルの予告・落ちる煙の尾・無線の字幕を止めて、30F(`kSkipBlackFrame`)で暗転 → `SetIsBattleEnd(true)` でリザルトへ(普通の終わりと同じ流れ)。フェーズの進行は止める。
- 案内: 右下に Yのアイコン＋「長押しでスキップ」、Yのまわりの輪が長押しの分だけ赤くたまる(`EndingUI::DrawSkip`、値は .cpp 先頭の `kSkip〜`)。出口が近づき始めたときと、A/B/X/Y を押したときに180F出す。
  `BattleManager::EndingScreen` に `skipPromptAlpha` / `skipHoldRate` を足した。
- 確認: TunnelEnding.cpp / EndingUI.cpp のコンパイルは通った。リンクは別の作業中の SceneMain / CheckpointManager の変更で止まっていて未確認。**ゲームでの確認はまだ**(F7 でエンディングを始めて試せる)。

### 2026-11-25 リスポーン(死んだら SceneMain を作り直して最後のチェックポイントから)
- 方針(会話で決めた A 案): 死んだら引き継ぐ物を `Battle/RespawnInfo`(新規、vcxproj/filters に登録)にまとめ、`SceneMain` を作り直す。敵・死体・血の跡・攻撃権などは作り直しで全部消える。
  - `RespawnInfo`: `checkpointIndex`(-1 なら最初から) / `killCount`(戻ったときの撃破数) / `recorder`(`ResultRecorder` をまるごと。タイム・技・最大コンボ・死んだ回数は続きから)。
- 流れ: `SceneMain::NormalUpdate` で死んだら `MakeRespawnInfo()` → `GameOverScene(controller, stageType, info)` を積む → 「死」の後 A(案内の字は「再開」)→ `ResetScene<SceneMain>(stageType, info)`。**タイトルへは戻らなくなった**。
  - 撃破数: チェックポイントのフェーズが始まっていればそのときの数(`PhaseManager::GetKillCountAtPhaseStart`)、まだなら今の数。チェックポイントが無ければ0から。
  - 死んだ回数: `ResultRecorder::OnPlayerDead()`(`m_deathCount`、`MakeResult` で `deathCount` に入る)。落下死も数える。
- 作り直した `SceneMain::Init`(`m_respawn` があるとき):
  - チェックポイントの読み込みをプレイヤーの Init の直後に移し、プレイヤーを `position` に置いて `Player::SetFacing(rotY)`(新規)で向ける。
  - `PhaseManager::Init(..., startPhase, killCount)`: `StartFromPhase` でそのフェーズの敵だけ出す。Start の行・フェーズの頭のイベント(チュートリアルなど)は通らない。BossAppear の行の to 以上のフェーズならボス戦の視野角と攻撃の上昇をすぐ入れる(`ApplyBossSettings`、ChangePhase の BossAppear もこれを呼ぶ)。
  - 扉は `Stage::SnapGates` / `Gate::Snap` で動かさずにそのフェーズの開け閉めにする。
  - `CheckpointManager::Init(player, startIndex)`: そこまで演出なしで起動済み、次のチェックポイントにエフェクト。
  - 記録は `*recorder = m_respawn->recorder`。カメラは `CameraManager::Init(player, stage, angleH)` に最初の角度を渡し、`PlayerFollowCamera::SnapToPlayer` でプレイヤーの後ろにすぐ置く(前は位置が原点から始まり、寄ってくるように見えた。普通のスタートも同じ)。登場演出(ステージ1の屋上・チュートリアルの落下)はしない。
- 確認: Debug(x64)のビルド・リンクは通った。一時コード(起動の引数で RespawnInfo を作る、消した)でステージ1の CP_Holo(フェーズ5)と CP_Boss(フェーズ13)から始めて、位置・向き・カメラ・フェーズ・敵の出し直し・撃破数・ボス戦の視野角を画面で確認した。**実際に死んでからの流れ(GameOverScene → 再開)はまだ見ていない**。
- まだ: 落下死もチェックポイントに戻る(前の案の「最後に着地した場所に戻すだけ」はやっていない)。死亡演出の「鬼火から復帰」は無い(すぐ立っている)。前のフェーズの生き残りは戻らない。アイテムの使用回数は引き継いでいない(まだ数えていない)。

### 2026-11-25 RT 長押しで次のチェックポイントを見るカメラ(LookingNextCamera)
- `Camera/CameraState/LookingNextCamera.h/.cpp`(vcxproj/filters に登録)。`CameraStateBase::Type::LookingNextCamera`(32)、`CameraManager::CameraStateName::LookingNextCamera`。
  - 位置: プレイヤーの頭(足元 + 高さ150)から、プレイヤーの前の逆へ距離300・上へ5度(PlayerFollowCamera::FixCameraPos と同じ回転行列の計算)。注視点はプレイヤーの頭から次のチェックポイントの方向へ300(`kLookDistance`)。値は .cpp 先頭。
  - **前の向きは Enter のときだけ見る**(Enter で `m_angleH` に入れる。移動はカメラ基準なので、毎フレーム見ると歩いたときにカメラが回り続けるため)。位置はプレイヤーについていく。
  - 入るときは15FのSlerp(プレイヤー中心・EaseOut)。Exit で見ていた向きを角度にして、離したあとの追従カメラはその向きから始まる。
- 出入り: 入るのは `CameraManager::SyncLookingNextState`(`Update` の `SyncLockOnState` の次)。RT を押していて・次のチェックポイントがあり・ロックオンしていなくて・今が追従カメラか BattleSmoothCamera なら入る。戻るのは BattleSmoothCamera と同じく自分の `Update` で、離すか次のチェックポイントが無くなったら追従カメラへ。
- チェックポイントは `CameraContext::m_checkpointManager`(`SceneMain::Init` で `SetCheckpointManager`)、`CameraManager::GetNextCheckpointPos`。
- ボス戦の視野角のオフセット(`IsFovOffsetCamera` に追加)が効く。**ステージとの当たり判定はしない**(`IsStageCollisionCamera` で外した。補正の戻りが注視点からの距離を1割ずつ伸ばすので、注視点が前に動くと寄ってから遠のいて見えた)。壁を背にするとカメラが壁にめり込む・壁ぎわで押すと補正の分だけ飛ぶ。
- RT はほかに Debug ビルドの「必殺技中に RT で必殺技の状態を消す」(`Player.cpp`)だけで使っている。
- 確認: Debug(x64)のビルドは通った。**ゲームでの確認はまだ**(Release のゲームが起動中で、確認用の起動ができなかった)。
- (追記)出入りの条件はユーザーが「追従カメラからだけ入る」に変えた(BattleSmoothCamera からは入らない)。ニア・ファーは Enter で 100 / 1500、Exit で SceneMain と同じ 100 / 5000 に戻す。

### 2026-11-25 次の目的地を見ている間の紋(LookNextUI)
- 案はモック `../tools/LookNextMock/looknext_mock.html`(A〜E)で比べて、**A 目的地の紋**に決めた。そのあと、出す場所は**カメラの注視点**、距離の文字・画面の外の矢じりは無しにした(ユーザーの指定)。
- `UI/Target/LookNextUI.h/.cpp`(UIBase 継承、Front、vcxproj/filters に登録)。`UIManager::InGameInit` で LockOnReticleUI の次に登録(CameraManager を渡す)。
- 出す条件: 今のカメラが `LookingNextCamera`。今のカメラの `GetTarget()` の位置に、銀の円＋回る赤い菱形＋目盛り4本＋赤い点の紋(画像は使わず DrawCircleAA / DrawLineAA で描く)。カメラの後ろなら出さない。
- 入りは 1.6倍から12Fで縮む(アルファは5F)、離したら10Fで消える(消える間は最後の注視点)。値は .cpp 先頭。
- 確認: Debug(x64)のビルドは通った。一時コードで RT を押したことにしてステージ1で撮った(`../tools/LookNextMock/game_A_target.png`)。紋が画面の真ん中(注視点)に出る。一時コードは消した。
- LookingNextCamera の値はユーザーが変えた(距離50・ニア200・ファー5000)。プレイヤーはニアより手前に入るので映らない。
- (11/25 追記)注視点はチェックポイントそのもの(ファー5000より遠いことがある)なので、`LookNextUI::Draw` のカメラの後ろの判定を z ではなくカメラの前向きとの内積にした(z>=1 で弾かれて出ていなかった)。
- (11/25 追記)`LookingNextCamera::Exit` で、カメラ→注視点の向きのまま注視点を `kLookDistance`(300)に寄せる(`m_target` を書き換える。次のカメラのブレンドが遠い注視点から始まって変になるため)。前は `m_goalTarget` を書き換えていて効いていなかった。

### 2026-11-25 次の目的地を見ている間の画面効果(LookNextFxUI)
- 案はモック `../tools/LookNextMock/postfx_mock.html`(A〜E、並べた画像は `postfx_sheet.png`。元は `postfx_mock_src.html` を直して `MakePostFxMock.ps1`)。**C に決定**: 色を抜いて目的地の周りだけ残す＋墨のふち＋入りだけ目的地へ吸い込む放射ブラー。
- `UI/Effect/LookNextFxUI.h/.cpp`(UIBase 継承、Front、vcxproj/filters に登録)。`UIManager::InGameInit` で **LowHpInkUI の前**に登録(ほかのUIは効果の後に描くので HUD・紋にはかからない)。
  - `Draw` で `GetDrawScreenGraph` で今の画面を `MakeScreen` に写し、`Render/Shader/LookNextFxPS.hlsl`(b11、t0 画面・t1 `bloodUI/ink_vignette.png`)で全画面に描き直す。
  - 効き具合は今のカメラが `LookingNextCamera` か(トドメ・エンディング・イベント中は0)。入り10F・戻り15F(実フレーム、EaseOut)、放射ブラーは入ってから12F。目的地はカメラの注視点のスクリーン座標(離して消える間は前の位置)。
  - 強さ(彩度0.08・明るさ0.8・円0.22・ぼけ0.55・中1.15・墨0.55・ブラー0.10)は hlsl の先頭、時間は .cpp の先頭。
- 確認: Debug・Release(x64)のビルド、fxc のコンパイルは通った。一時コードで効果をかけっぱなしにしてステージ1(登場演出のカメラ)で撮り、真ん中だけ色が残り・周りが灰色・ふちが墨で暗くなるのを確認(一時コードは消した)。**実際に RT を押しての確認はまだ**(入りのブラー、目的地の位置、重さ)。

### 2026-11-25 地上弱スキル1段目のエフェクト(GleamLight1)・F9 で確認
- 方針(会話で決めた): スキルを地上弱(LB＋X)と地上強(LB＋Y)に分ける。今のスキル(打ち上げ→空中)を地上強にし、地上弱は新しく作る(3段の予定)。地上弱のスキル(入口・コンボ番号・CSV・判定)は**まだ作っていない**。
- 見た目は NG4 のリュウの閃華の弱(L2＋□□□)が元(調査は `../EffectTools/RyuGleamLightRef/README.md`)。作業ファイル・版・保持リストは `../EffectTools/GleamLight/README.md`。
- 1段目: 分身がほどけて前へ斬り抜ける → 敵を中心に6方向から2Fおきに分身が斬り抜ける連鎖 → 白い残像。分身は光らない白(白い切り絵)、白青の風の帯。赤い線は無し。空中スキルの分身(回る)とはテンポが違う。
- `data/Effect/Skill/GleamLight1.efk`(テクスチャ `Texture/GL_WindRibbon.png`、分身のモデル・ノイズは GhostDash と共通)。エフェクトの +Z が前、斬り抜けは0→30(20倍で600)、敵の想定は Z=15(300前)。
- **F9 でプレイヤーの足元から前向きに再生**(`AsyncData::DebugGleamLight1Effect`、20倍)。F7 はエンディングの確認で使っていたので F9 にした。`PlayDebugSkillEffect` に前へずらす距離の引数を足した(F5/F6 は今まで通り300)。
- Debug(x64)でビルドは通った。`-bench=120 -stage=3` は正常終了。**ゲームで F9 を押して見る確認はまだ**。
- (追記)**弱2・弱3のエフェクトも作った**: `data/Effect/Skill/GleamLight2.efk`(X 字の交差 → 10回の連鎖 → 放射状の白い筋)・`GleamLight3.efk`(跳び上がり → 突き下ろし → 風の渦 → 着地の輪・破片・筋・白い残像)。テクスチャ `GL_Streak.png`・`GB_Shard.png`(ガードブレイクのものと同じ)を `Texture/` に足した。弱3の残像は `Ghost_AirSlam_Impact.efkmodel`(空中スキルと共通のモデル)。
  - **F9 を押すたびに弱1 → 弱2 → 弱3 の順に出る**(`AsyncData::DebugGleamLight1〜3Effect` は連続した値、`SceneMain::m_debugGleamStep`)。
  - Debug(x64)でビルドは通った。`-bench=120 -stage=3` は正常終了。**ゲームで見る確認はまだ**。作業ファイル・中身は `../EffectTools/GleamLight/README.md`。

### 2026-11-25 ソードマンだけ明るかった件
- 原因: `Enemy.mv1` のマテリアルに自己発光(Emissive 0.867)が入っていた(ガンナーは0)。`LitModelPS` は「自己発光＋環境光」を足すので、ソードマンだけ白っぽく明るかった。
- `Enemy.mv1` と部位(`Part/Swordman/LeftArm.mv1`・`Head.mv1`、`Part/Gunner/LeftArm.mv1`。どれも 0.89〜0.95 入っていた)の自己発光を0にして上書き保存した(圧縮なし。マテリアル・アニメ・テクスチャの数は同じ)。元は git の HEAD にある。
- **Unity から書き出し直して mv1 を作り直したら、自己発光が戻っていないか見ること**。ゲームでの見た目の確認はまだ。

### 2026-11-25 LT の発動演出で吸い込むものを血しぶきの塊にした
- `data/Effect/Skill/BloodWingActivate.efk / .efkefc`(0〜40F の吸い込みだけ変更。閃光・爆発・斬撃・翼はそのまま)。前は同じ太さの赤い Track の線(管)が集まるだけで、血に見えなかった。
- 一度、線を BloodHit の色・太さに合わせて塊や滴を混ぜたが、**ユーザーに「吸い込まれていくものを血にしてほしい」「全然だめ」と言われた**。線や、移動方向ビルボードで細長く伸びた破片は「赤い線」に見える。
- 今の作り: 吸い込むものは**血しぶきの塊** `BloodClot`(空中から22個)・`FloorClot`(床から12個)。塊は None で、Easing(EaseInCubic、中間点は `IsRandomGroupEnabled` で始点と同じ乱数)で付け根へ飛ぶ。子に BloodHit と同じテクスチャの
  `ClotChunk`(BH_Chunk_c ×3)・`ClotBlob`(BH_Core_d ×1)・`ClotShred`(BH_Shred_c ×1)・`ClotFine`(BH_Fine_c ×10、移動方向ビルボード)・`ClotThread`(暗い細い Track)。子は親と同じ寿命20Fで、ばらけた位置(Easing の始点 ±0.3〜1.5)から親の位置へ寄りながら小さくなる(`Removal.WhenParentIsRemoved`)。
- **形を見せるスプライトは `RotatedBillboard`(Billboard=3)＋ RotationValues の z をランダム**。`Billboard`(0)では z の回転が効かず、全部縦向きにそろった。
- 全部を `Vortex`(None、Y 軸に 3.5°/F)の子にして渦を巻いて集まる。ばらの滴 `AbsorbFine`(40個)・もや `InMist` も残している。付け根に血の塊 `CoreBlob`(BH_Core_d)を足し、光る玉(`ChargeCore` の色を暗く、`ChargePulse` の加算を 150→85)を弱めた。
- 書き出しは今まで通り DummyBody を消して export(保存はしない)。
- 確認: 一時コードでデモステージの200F目に発動させ、前と今を撮って比べた(`../EffectTools/BloodWing/compare_absorb_blood.png`、上=前・下=今。一時コードは消した)。Release(x64)のビルドは通った。**実際に LT を押しての確認・暗いステージでの見え方・重さの測定はまだ**。
### 2026-11-25 溜め攻撃のエフェクト(A・B・C・E の4案 → A に決定)
- **詳しくは `../EffectTools/ChargeAttack/README.md`**。案のモックは `../tools/ChargeMock/charge_mock.html`。
- 溜め攻撃の2段は**横に回る斬り**だった(1段目 `Combo_Attack_04_03` は地上で約1回転、2段目 `04_04` は跳んで降りながら約1回転)。弧は Ring の Crescent を水平に置いて走らせる。
- データ: `data/Effect/ChargeAttack/〇_Charge / 〇_Slash1 / 〇_Slash2.efk`(〇 = A B C E)と `Texture/`。1/20で作成、20倍で再生。
- `AsyncData::ChargeAChargeEffect`〜`ChargeESlash2Effect`(12個、連続した値)。**F11 で案を A→B→C→E に切り替える**(`System::GetDebugChargeEffectType` / `GetChargeEffectKey`、最初は E)。`SceneMain::m_wasF11Pressed`。
- 再生: `PlayerStateCharge::Enter`(溜め。Update で足元についていかせ、Exit で止める。`m_effectHandle`)、`PlayerStateChargeAttack::StartPhase`(段ごと)。向きは `atan2(前.x, 前.z) + π`(+Z を前にして作ったため)。
- 確認: 一時コードでステージ1で溜め → 溜め攻撃を自動で出して4案とも撮った(`../EffectTools/ChargeAttack/game_A/B/C/E.png`。一時コードは消した)。1段目・2段目とも弧の先が刀の先と同じ向きに回る。Debug・Release(x64)のビルドは通った。
  **実際に Y を長押ししての確認はまだ**(離すタイミング・敵に当たったときの見え方・暗いステージでの墨の見え方)。
- (追記)**A と C に絞った**(ユーザーの希望: 赤を強く・どの方向からも見える・範囲を大きく)。**F11 は A↔C、最初は A**。B・E の .efk と AsyncData は残っている(決まったら消す)。
  - 横から見ると水平の輪は線になるので、**縦の帯の Ring**(外側 Location.y を負=上、内側を正=下にして同じ半径に立てる)を足した。A は黒い煙の帯＋赤い光の帯(加算)、C は墨の帯＋赤い光の帯。輪の大きさは約1.25〜1.35倍(A 1段目の外側 8.5→10.6、C 6.6→8.8)。
  - A: 輪・煙を血の色寄りに、縁の赤を太く明るく、弧に沿って赤いもや(ビルボード)、溜めは刀の赤を強め、15F後に体のまわりから赤いもやが立ちのぼる。
  - C: 墨の下に朱の筆(外へはみ出す)、赤いしずく、2段目の着地に朱の墨の輪と赤い飛沫。溜めは円相の外に朱の円相・赤い飛沫・立ちのぼる墨と赤の煙・A と同じ刀の赤。
  - エディタを別のセッションと取り合いになったので、**.efkefc をスクリプトで直接書き換えた**(`../tools/EfkXml/`、今回の書き換えは `../EffectTools/ChargeAttack/edit_AC_v2.ps1`)。
  - 一時コードでステージ1で撮った(`../EffectTools/ChargeAttack/game_A2.png` / `game_C2.png`。一時コードは消した)。Debug・Release(x64)のビルドは通った。**実際に Y を長押ししての確認はまだ**(A は赤いもやが画面を大きく覆う。多ければ減らす)。
- (追記)**A 案(赤黒の瘴気)に決定**。F11 の切り替え(`m_wasF11Pressed`・`GetChargeEffectKey`・`m_debugChargeEffectType`)は消した。
  - `AsyncData::ChargeChargeEffect / ChargeSlash1Effect / ChargeSlash2Effect`。データは `data/Effect/ChargeAttack/Charge.efk / Slash1.efk / Slash2.efk`(元は A_〜)、テクスチャは A で使う5枚だけ。B・C・E の .efk と使わないテクスチャは消した(元のデータ `../EffectTools/ChargeAttack/〇_〜.efkefc` は残っている)。
  - Debug・Release(x64)のビルドは通り、Release の `-bench=240 -stage=3` は正常に終わった。
### 2026-11-25 必殺技(LT2回)の溜めで吸い込むものも血しぶきの塊にした(UltBloodAbsorb)
- LT の羽の発動演出(上の欄)と同じ作りに置き換えた。前の赤い線(`Stream` の Track 64本)は消した。光る玉 `Core`(UBA_Glow)はそのまま。
- `data/Effect/Blood/UltBloodAbsorb.efkefc` の中身: `Vortex`(None、Y 軸に 3.5°/F、寿命62F)の子に、空中から集まる `BloodClot`(26個・1.1Fおき)、床から這うように集まる `FloorClot`(14個・1.8Fおき、始点 y=-4.8)、ばらの滴 `AbsorbFine`(40個)。塊の子(Chunk/Blob/Fine/Shred/Thread)は羽と同じ。テクスチャは `Blood/Texture/` の BH_*。
- **羽は14倍、これは20倍で再生するので、塊の大きさ・ばらけ方は羽の0.7倍**にした。糸(`ClotThread`)は近いカメラで長く伸びたので寿命を5→3Fにした。
- 塊は始まって約45Fで刀の根元に集まり終わる(刀が伸び始めるのは約41F)。Kingmech のトドメ(`KingmechFinisher`)でも同じエフェクトが出る。
- 確認: 一時コードでデモステージの200F目に `PlayerStateUlt` に入れ、前と今を撮って比べた(`../EffectTools/BloodExec/compare_ult_absorb_blood.png`、上=前・下=今。一時コードは消した)。Release(x64)のビルドは通った。**実際に LT を2回押しての確認・暗いステージ・Kingmech のトドメでの見え方はまだ**。
- (追記)**液体の血を吸い込む形に作り直した**(ユーザーの依頼)。塊の版は `../EffectTools/BloodExec/UltBloodAbsorb_clot/` に控えてある(efkefc と efk を写せば戻る)。
  - 今の中身: `Vortex` の子に `Flow`(床から16本)・`FlowAir`(空中から8本)・`AbsorbFine`(滴24個)。`Flow` は None で、Easing(EaseInCubic・中間点は同じ乱数)で付け根へ。子は
    `FlowBody`(Track、寿命6F、幅 尾0/中0.2/頭0.3。左右を暗く(45,1,8)中央だけ明るく(235,70,88)してつや、フェードアウトなし)・`FlowHead`(BH_Core_d の塊)・`FlowDrip`(流れから落ちる滴、PVA の加速度 y=-0.014、生まれた場所に残る)・`FlowPool`(床の血だまり、Billboard=Fixed で X=-90、縮んで消える。`Flow` だけ)。付け根に集まる塊 `CoreBlob`(BH_Core_d、大きくなる)。
  - 試してだめだったもの: Track を太く(頭0.65)するとピンクの半透明の管(触手)に見えた。AlphaTexture＋AlphaCutoff で尾を崩すと点線の細い線になった。滴を `WhenCreating_FollowParent` で頭に遅れてついてこさせると、流れにとげが生えたように見えた。
  - この版は線っぽさが残ったので、11/26 に下の三日月の帯の形に作り直した(この版は `../EffectTools/BloodExec/UltBloodAbsorb_liquid1/` に控え)。

### 2026-11-26 必殺技の溜めで吸い込む血を「三日月の帯で渦を巻く液体」に作り直した
- ユーザーに「血の液体をもっと勉強して再チャレンジ」と言われた。**勉強したことは `../EffectTools/BloodExec/液体の血の勉強.md`**(NG4 の録画の分析・VFX の作り方・だめだったもの)。
- NG4 では、液体の血は遠くから一直線に来るのではなく、体のまわりを**幅の広い三日月の帯**が球をなぞるように回り、暗い破片としぶきが一緒に飛ぶ。床の血は床の上を回りながら縮む弧になる。それをまねた。
- `UltBloodAbsorb.efkefc` の今の中身(`Vortex` の子。Flow/FlowAir/FlowPool は消した):
  - `Swirl`(None、20個・1.3Fおき・寿命22F、向きをランダム x±75 y0〜360 z±40)＞ `SwirlBand`(Ring の Crescent。始まりの角度 0→260、終わり 120→310 で走る弧。外の半径 9→1.4・内 6.3→0.7 を StartSlowly2 で縮める。合成、中心 (200,16,38)・ふち (95,4,16,190))＋ `SwirlGlow`(同じ形で加算、中心 (255,50,80,70))。
  - `FloorSwirl`(None、X=90 で床に寝かせる、y=-4.75、10個)＞ `FloorBand`(外 13→2・内 11.6→1.5 の細い帯、暗め)。
  - `Shard`(BH_Shred_c の暗い破片 30個、Easing で中心へ回りながら集まる)、`AbsorbFine`(滴24個)。`CoreBlob`・`Core` はそのまま。
  - 帯の画像 `Texture/UBA_LiquidArc_a.png`・`UBA_LiquidArc2_a.png`(`../EffectTools/BloodExec/gen_liquid_arc.ps1` で作る。U が弧の向きで尾0→頭1)。
- 確認: 一時コードでデモステージで撮って塊の版と比べた(`../EffectTools/BloodExec/compare_ult_absorb_swirl.png` 上=塊・下=今、`ult_absorb_swirl_F15.png`。一時コードは消した)。Release(x64)のビルドは通った。**この形に決定(ユーザー OK)**。まだ: 実際に LT を2回押しての確認・暗いステージ・Kingmech のトドメでの見え方。床の帯は今のカメラではほとんど見えない。控え: 塊の版 `UltBloodAbsorb_clot/`、Track の液体の版 `UltBloodAbsorb_liquid1/`。

### 2026-11-26 LT の羽の発動演出にも三日月の帯を少しだけ足した
- ユーザーの希望。必殺技の溜め(UltBloodAbsorb)の `Swirl`(三日月の帯＋加算の帯)を `BloodWingActivate.efkefc` の `Vortex` の子(InMist の次)に足した。血しぶきの塊はそのまま。
- 少しだけなので 8本(2.5Fおき、2F目から)。羽は14倍・溜めは20倍で再生するので、半径・位置は溜めの版の約1.43倍(外 12.9→2・内 9→1)。画像は `Skill/Texture/UBA_LiquidArc_a.png`(Blood/Texture から写した)。
- 書き出しは今まで通り DummyBody を消して export → 開き直し。確認: 一時コードでデモステージで撮った(`../EffectTools/BloodWing/wing_activate_swirl.png`。一時コードは消した)。Release(x64)のビルドは通った。

### 2026-11-26 必殺技の溜めの血の吸い込みを「暗い血を引きはがして吸い込み、縮んで光ってはじける」形に作り直した(UltBloodAbsorb v2)
- ユーザーの依頼「もっと印象強く・液体の血を吸い取っていくように・NG4 の必殺技のエフェクトを勉強して」。NG4 の血の翼の発動(`Videos/画面録画/画面録画 2026-07-02 145333.mp4` の 12.2〜13.0 秒)を1コマずつ見た。分析は `../EffectTools/BloodExec/液体の血の勉強.md` の追記。要点: **吸い込む間の血は暗く光らない → 集まりきった瞬間だけ赤く光ってはじける**、線ではなく大きな液体の面、縮んでから解放。
- 2案(A 控えめ・B 大胆)から **B を選んだ**。控え: 三日月の帯の版は `../EffectTools/BloodExec/UltBloodAbsorb_swirl/`(efkefc と efk を写せば戻る)。
- 作り方: `../EffectTools/BloodExec/edit_absorb_v2.ps1`(EfkXml で今の xml を書き換え。羽の発動演出 `BloodWingActivate` の閃光・爆発を 0.7倍で持ってくる)のあと、エディタで時間・大きさを直した。**今の efkefc のほうが新しい**(スクリプトをもう一度流すと直しが消える)。
- 中身(エフェクトのフレーム。ゲームでは Enter から数えて、刀が伸び始めるのが約41F):
  - `Vortex` の子: `Pool`(床の血だまり 8個、広がってから中心へ寄って縮む)、`Peel`(床に寝た状態(X=90)から Rotation の Easing で起き上がりながら縮む帯 22本、4F〜)、`AirSheet`(空中の帯 14本、10F〜)、`Shard`(40個)、`AbsorbFine`、`InkMist`(暗いもや 18個)。帯の色は暗い深紅でふちが黒い(普通の合成、加算の帯 SwirlGlow は消した)。縮みは StartSlowly3 で最後に一気に吸い込む。
  - `CoreBlob`(6〜40F で大きくなる)→ `Squeeze`(39F、一度縮む)→ 42F〜 `Core`(赤い光、明るさを最初に)・`BurstGlow`・`BurstHalo`(大きく薄い赤)・`BurstFlashH/V`(白い線)・`BurstSpike`(とげ 36本、放射状)・`BurstChunk`・`BurstMist`・`FloorFlash`(床の赤い光)・`AfterPulse`(46F〜 脈打つ)。
  - 画像(`data/Effect/Blood/Texture/`): `UBA_InkSheet_a / UBA_InkSheet2_a`(ふちが黒い煙に崩れる液体の面)・`UBA_Pool_a`・`UBA_Spike_a`(`../EffectTools/BloodExec/gen_ink_sheet.ps1` で作る)、`BWA_SlashStreak`・`ImpactGlow`(Skill/Texture から写した)。使わなくなった `UBA_LiquidArc_a / 2_a` は控えの版が使うので残している。
- 最初は帯の半径が 13(20倍で260)で、溜めのカメラ(距離230〜300)より外から来て画面の手前を巨大な赤い形が横切ったので、Peel 8.5・AirSheet 7 に縮めた。
- 確認: 一時コード(`-ulttest`、デモステージで200F目に PlayerStateUlt に入れて3Fおきに撮る)で前と今を撮った(`../EffectTools/BloodExec/compare_ult_absorb_v2.png` 上=前・下=今、今のコマは `game_v2/`。撮り始めのタイミングが前と今で少しずれている)。一時コードは消した。Debug(x64)のビルドは通った(Release はゲームが起動中で上書きできなかったので未ビルド)。
- **この形に決定(ユーザー OK)**。まだ: 実際に LT を2回押しての確認・暗いステージ・Kingmech のトドメ(同じエフェクト)での見え方・重さの測定。床の血だまりは今のカメラでは低くてほとんど見えない。帯は太くつやがあるので、見え方によっては「赤い牙・角」に見えるかもしれない。
- (追記 v3)ユーザーから「YouTube `9eDsgRaA3FY`(NINJA GAIDEN 4 絶技集)の35秒ぐらいの液体で」と言われて作り直した。v2 は `../EffectTools/BloodExec/UltBloodAbsorb_v2/` に控えた。
  - 動画の 34.85〜35.2 秒の血: 暗い深紅で光らない、**細い筋がたくさん束になって流れるしぶきの面**、ふちは細い糸にほつれてくっきり(ぼけた煙ではない)、飛ぶ滴は頭が丸く尾が細く伸びて少し曲がる。v2 の「つやの強い太い管＋黒い煙のふち」は違っていた。
  - 画像 `UBA_StreakSheet_a / 2_a`(Ring 用。90本の細い筋＋離れた滴、U が流れる向き)・`UBA_Strand_a`(2x2、1コマ 128x512、上が頭)。`../EffectTools/BloodExec/gen_streak_sheet.ps1` で作る。
  - `AirBand`・`PeelSheet` を StreakSheet に(色 ふち(95,4,12)・中(165〜175,12〜14,28〜30)、アルファは全部255で画像のアルファに任せる)。`Shard` と `BurstSpike` を Strand に(移動方向ビルボード、UV アニメ 2x2)。`InkMist` は薄く(A 80)。時間・流れは v2 のまま。
  - 確認: 一時コードでデモステージで撮った(`../EffectTools/BloodExec/compare_ult_absorb_v3.png` 上=v2・下=v3、コマは `game_v3/`)。一時コードは消した。Debug(x64)のビルドは通った。`UBA_InkSheet*`・`UBA_Spike_a` は v2 の控えが使うので残している。

### 2026-11-26 LT の羽の発動演出の吸い込みも必殺技の溜め(v3)の液体にした
- ユーザーの依頼「羽を出すときもその感じで」。控え: `../EffectTools/BloodWing/BloodWingActivate_swirl/`(三日月の帯＋血の塊の版)。
- `../EffectTools/BloodWing/edit_bwa_v3.ps1` で `BloodWingActivate.efkefc` の `Vortex` から `Swirl`・`BloodClot`・`FloorClot` を消し、`UltBloodAbsorb` の `Pool`・`Peel`・`AirSheet`・`Shard`(→ `Strand`)・`BurstSpike` を 20/14 倍(1.43)で持ってきた。床の高さは y=-9.75。`InMist`・`ChargeCore` を暗く(光らせない)、`ChargePulse` を 28→34F に。閃光・爆発・斬撃・羽はそのまま。
- 画像 `UBA_StreakSheet_a / 2_a`・`UBA_Strand_a`・`UBA_Pool_a` を `Skill/Texture/` に写した。
- 書き出しは今まで通り DummyBody を消して export → 戻す(efkefc は DummyBody 入りで保存)。
- 確認: 一時コード(200F目に `m_isUltimating = true` と `StartBloodWingActivate()`)でデモステージで前と今を撮った(`../EffectTools/BloodWing/compare_wing_activate_v3.png` 上=前・下=今、コマは `game_v3/`)。一時コードは消した。Debug(x64)のビルドは通った。**実際に LT を押しての確認はまだ**。
- (追記)ユーザーの依頼「ステージ1の最後の演出の最初の血を集めるやつも変えて」。Kingmech のトドメの構え(`KingmechFinisher` の Phase::Stance、70F)は `UltBloodAbsorb` をそのまま使っているので、**v3 にした時点で変わっていた**。42F のはじけも構えの中に収まる。一時コード(デモステージでプレイヤーの前800に Kingmech を出して `StartFinisher`)で前と今を撮った(`../EffectTools/BloodExec/compare_kingmech_finisher_absorb_v3.png` 上=前・下=今、拡大 `kingmech_finisher_absorb_v3_zoom.png`、コマ `game_finisher_v3/`)。カメラがプレイヤーの後ろ380なので、血はプレイヤーのまわりに小さめに見える。一時コードは消した。本当の闘技場での見え方はまだ。

### 2026-11-26 強攻撃の溜め中のエフェクトの案を8つ作った(F11 で切り替え)
- **詳しくは `../EffectTools/ChargeHold/README.md`**。案のモックは `../tools/ChargeHoldMock/charge_hold_mock.html`。ユーザーが見て決める(まだ決めていない)。
- 作った案: C 風を呑む / D 紅の闘気 / E 赤い雷 / F 重圧・地割れ / H 鬼の眼光 / J 残像が重なる / K 動画の型(青→赤の2段) / L 白銀→紅。A は今の `Charge.efk`。データは `data/Effect/ChargeHold/`。
- **F11 で A → C → … → L と切り替える**(左上に名前が2秒)。`System::CycleChargeHoldType / GetChargeHoldEffectKey`、`AsyncData::ChargeHoldCEffect`〜`ChargeHoldLEffect`(連続した値)、`SceneMain::m_wasF11Pressed / m_chargeHoldLabelFrame`。`PlayerStateCharge::Enter` で今の案を再生。F の案だけ15Fで画面を揺らす(`m_isShaken`)。
- J・K・L は**プレイヤーの溜めの構えを焼いたモデル**(`../tools/PlayerAnim/posemodel.cpp`)を使う。止まったポーズなので、構えはじめと体の上下でふちの光が少しずれる。頂点17万の重いモデル。
- 確認: Debug・Release(x64)のビルドは通った。一時コードでステージ1で Y を自動で長押しして9案とも撮った(`../EffectTools/ChargeHold/game_sheet_0/1.png`・`game_JKL_culling.png`。一時コードは消した)。**実際に操作しての確認・重さの測定はまだ**。
- (追記)**D を作り直した(v2)**: ユーザーが D 寄りで、溜め中と溜まりきったときを分けたいと言った。溜め中は赤い火の粉が体へ吸い込まれて足元が低く暗く燃えるだけ、15Fで燃え上がり・床の赤い輪・切先の光、そのあとは全身に明るい炎＋橙の芯＋刃が赤く光り続ける。詳しくは `../EffectTools/ChargeHold/README.md`。前の版は `../EffectTools/ChargeHold/old/`。一時コードでステージ1で撮って確認した(`game_D_v2.png`。一時コードは消した)。Debug・Release のビルドは通った。
- (追記)**D の別パターン D2〜D5 を足した**(D v2 が微妙と言われたため)。D2 黒い炎→赤黒 / D3 だんだん大きく / D4 刀から燃え移る(溜まった後は炎の刀) / D5 鼓動(輪が縮む → 溜まった後は脈打つ)。`AsyncData::ChargeHoldD2Effect`〜`D5Effect`(D と E の間)、`kChargeHoldTypeNum` 13。F11 の順は A, C, D, D2, D3, D4, D5, E, F, H, J, K, L。比べた画像は `../EffectTools/ChargeHold/game_D_variants.png`(一時コードで撮った。消した)。Debug・Release のビルドは通った。
- (追記)**A の方向で A2〜A5 を作った**(ユーザー: A の方向で、チャージとチャージ完了をわかりやすく)。共通で 完了の合図を強く(切先の大きな十字・刀全体の赤い光・瘴気が弾ける)、赤は完了後だけ。溜め中は A2 吸い込む / A3 刃が黒く染まる / A4 灰色の煙 / A5 A2＋A3。`AsyncData::ChargeHoldA2Effect`〜`A5Effect`(一覧の先頭、`kChargeHoldTypeNum` 17)。F11 の順は A, A2, A3, A4, A5, C, D, D2〜D5, E, F, H, J, K, L。比べた画像は `../EffectTools/ChargeHold/game_A_variants.png`。Debug・Release のビルドは通った。

### 2026-11-26 ガードブレイクの演出の案のモックアップ(打ち上げを普段のコンボに移したあと)
- `tools/GuardBreakMock/guardbreak_mock.html`。強で割る → 崩れた瞬間 → チャンス(スロー0.2・×とY) → Y で山場の一撃、を棒人間で並べた。
- 崩れた瞬間: 今のまま / ① 武器を弾く(刀が回って飛び、地面に刺さる) / ② 筆の「崩」の字 / ①＋②。
- 山場の一撃: A 兜割り(Boss_LeapSlash で叩きつけ → Knock_Down) / B 胸を貫く(StabChest → 蹴り) / C 斬り抜け・納刀(遅れて割れる) / D 居合の一閃(白黒反転＋横一文字) / E 乱舞 / F 部位を斬る(ボス) / 比較: 今の打ち上げ。
- おすすめ(会話で出した): 雑魚は ①＋A、ボスは F。**まだ決めていない**。`#A,140,1` で止まる、`#all,140,1` で全部並べる(`sheet_all_140.png`)。

### 2026-11-28 ガードブレイク: 敵の武器を奪って血殺(方向の変更とモックアップ)
- 会話で決めた方向: 山場の一撃は確殺につながない(普通の確殺はよく出るので差がつかない)。**血殺**で決める。ボスと同じく雑魚も**跳び上がって**空から決める。**敵の武器を奪って使う**。銃の敵は外す予定なので、武器は剣とバズーカの2つ。
  - バズーカ: 空中で担いで何発か同時に撃つ → 血殺(決定)。剣: 投げるか斬撃を飛ばすか(まだ決めていない)。
- `tools/GuardBreakMock/guardbreak_steal_mock.html`: 割ると敵の武器が宙に舞う(チャンスのスローの間も回る) → Y で跳んで掴む → 奪った武器で決める → 血殺(赤い背景・黒い敵・白い爆発・「血」「殺」の画像はゲームの bloodUI)。剣 T / W / S1 / S2 / S3、バズーカ M。まわりの敵を巻き込むかを切り替えられる。
- (追記)**剣は「W 斬撃を飛ばす」に決定**(手間を減らすため)。
- (追記)**空中でバズーカを撃つアニメを作った**: `Player03.mv1` の99番 `Air_BazookaFire`(40F、30fps)、アニメCSVの key `AirBazookaFire`。掴む 3F / 担ぐ 4〜10F / **撃つ 14F** / 反動の一番 16F / 狙いに戻る 26F。左手だけで左肩に担ぎ、右手は刀のまま。作り方・バズーカの付け方(肩の上→手の上の向き)は `../tools/PlayerAnim/README.md`。
  - Unity の `PlayerAnimTool.cs` に `MakeBazooka` を足し、`ExportAll` に入れて100本で書き出し直した。今までの99本の差は最大0.013(`animcmp`)、三角形・マテリアルは同じ。前のモデルは scratchpad にだけ控え(`baz_conv/Player03_before.mv1`)。
  - (直した)最初の版は足が壊れていた: 元にした `Jump_Combat_Loop_0` を FBX 版から読んでいて、足の IK で両足が腰に寄っていた。ゲームと同じ Humanoid の `.anim` 版から読み、ジャンプの体のひねり(Y23°・Z14°)は取って前傾10°にした。作り直して入れ直した(99本の差は最大0.013のまま)。
  - 確認は `tools/PlayerAnim/bazshot.exe` の画像(`preview/baz_game.png`)と animplay だけ。**ゲームのコードからはまだ使っていない**(ステート・バズーカを手に付ける処理・撃つ処理はこれから)。
- 実装の見通し(会話で調べた): バズーカは `EnemyBazookaWeapon` が別モデル・`EnemyBazookaMissile` は撃つ側を `CharacterBase` で受けるので、当たり判定の陣営(`EnemyBazookaMissile.cpp` の `Faction::Enemy` 2か所と `EnemyBazookaMissileCol::OnCollision` のプレイヤー固定)を外から渡せばよい。剣は Swordman に武器のクラスが無く `Enemy.mv1` の一部らしい(別メッシュかは未確認)。投げは `KingmechGatling` / `PlayerStateBossPartThrow` を流用できる。
- (11/29)**試作をゲームに入れた(ユーザーが見て、よければ消して自分で作り直す前提)**。全部 `[GBSteal]` の印。
  - **流れはボスのガトリングの投げ返しと同じ**(最初に作った「割れた瞬間に武器が宙に舞う → 跳んで掴む → 斬撃を飛ばす」版はユーザーの指示でやめた): 割る → チャンス中に Y → `PlayerStateGuardBreakAttack`(打ち上げ → 切り上げ) → **切り上げ(GuardBreakAttack1)が剣・バズーカの敵に当たると、敵の手から武器が外れて回りながらプレイヤーの左手へ**(16F) → 切り上げのアニメが終わったら `PlayerStateGuardBreakSteal`(空中で止まる・`BossPartThrowCamera`) → 剣は投げる(空中弱攻撃5のモーション、17.2Fで投げる。速さはボスの0.3より速い0.5。雑魚は落ちるのが早いため) / バズーカは担いで撃つ(`AirBazookaFire` を4Fから0.6倍、14Fで5発。割った敵に3発、近くの敵2体まで1発ずつ) → 当たったら血殺 → 45F後に落下。ボスは今まで通り `PlayerStateBossPartThrow`。
  - 新しいファイル: `Battle/GuardBreakSteal.h/.cpp`(外れた武器・投げた剣・ミサイル・当たり。シングルトン)、`Character/Player/State/Attack/PlayerStateGuardBreakSteal.h/.cpp`。vcxproj/filters に登録。
  - 差し込み(全部 `[GBSteal]` で検索): `EnemyBase::OnDamage`(comboIndex が GuardBreakAttack1 なら `OnUpperHit`)、`PlayerStateGuardBreakAttack::UpdateUpAttack`(ボスの投げの分岐の次に、奪っていたら切り上げの後にこのステートへ)、`SceneMain`(Init・Update・Draw・デストラクタ)、`Player.h`/`EnemyBase.h`(friend、`m_gbStealWeaponHidden`)、`Player.cpp`(このステート中は落下に切り替えない)、`EnemyBazooka::Draw`(奪われたら武器を描かない)、`Application.cpp`(`-gbsteal` で二重起動を許す)。被弾などで切り上げ・このステートから外れたら武器は敵の手に戻る。
  - 剣の敵の剣はフレーム `Paladin_J_Nordstrom_Sword` を隠す。**外れた剣・左手の剣・投げた剣は仮でプレイヤーの刀のモデル**(敵の剣の別モデルが無いため)。左手の剣は前腕の向きに伸ばしているだけ。決めの一撃は `FixedAttackCol`(攻撃力99999、吹き飛ばし (6,-14)。空中にいてもHPが1残らないよう下へ)で、当てる前に `Player::StartSkillKessatsu`。ミサイルは `EnemyBazookaMissileEffect` を自分で動かし、爆発は Kingmech の爆発のエフェクト。
  - (仕様の変更)**ガードブレイクで敵を打ち上げない**: `ComboChain01.csv` のガードブレイクアタック0(index 20)のノックバックするYを 35 → 0。切り上げ(21)は元から0。プレイヤーは切り上げで上がる(moveSpeedY 40)ので、敵は地上・プレイヤーは空中から投げる・撃つ。ボス(Kingmech)の切り上げもこの行を使う。
  - (直した)**剣の敵が透明になっていた**: `Enemy.mv1` はフレームの名前と中身がずれている(`Paladin_J_Nordstrom.001`=剣、`Helmet.001`=盾、`Shield`=兜、`Sword`=体)。最初は `Sword` を隠していて体が消えていた。今は `.001` を隠す。
  - 打ち上げないので、プレイヤーは約6m上・敵は約1.2m前の地面になり、ボスと同じカメラ(`BossPartThrowCamera`)・今の血殺のカメラ(`SkillKessatuCamera`)では割った敵が画面の外に出る。**雑魚用のカメラと血殺を作る**(試作で見た目を確かめる)。案は `../tools/GuardBreakMock/steal_camera_mock.html`(C1〜C5 / K1〜K4)。**C3 肩越しに見下ろす・K2 画角そのまま・短く に決定して試作に入れた**:
    - カメラ `Camera/CameraState/GuardBreakStealCamera.h/.cpp`(`CameraStateBase::Type::GuardBreakStealCamera` = 33、vcxproj/filters に登録。`CameraStateName` には足していないので、`PlayerStateGuardBreakSteal::Enter` で `ChangeState(make_shared<...>)` で入れる)。位置 = プレイヤーの胸 ＋ 上260 − 敵の向き×220 − 右×90(武器を持つ左側)、注視点 = 敵の胸からプレイヤーの胸へ30%寄せた所(`kTargetToPlayer`。0だとプレイヤーが画面の上で切れた)。ブレンドはボスの投げのカメラと同じプレイヤー中心の Slerp(20F)。抜けるときにこのカメラのままならふだんのカメラへ。
    - 血殺 `GuardBreakSteal::HitEnemy`: `Player::StartSkillKessatsu` をやめ、`BattleManager::SetUltStart(40)` ＋ `SetTimeScaleForFrames(0.3, 30)`。カメラは切り替えない(血殺のカメラにしない)。値は .cpp 先頭の `kKessatsu〜`。
    - 自動の確かめで剣・バズーカとも撮った(プレイヤーが上、地上の敵が下に入る。バズーカはブレンドの途中でプレイヤーの頭が少し切れる)。
  - **確かめ**: 環境変数 `GBSTEAL_AUTO=sword` か `baz` ＋ `GBSTEAL_SHOT=フォルダ` で `2026_winter.exe -bench=460 -stage=5 -gbsteal`(トレーニングの部屋で敵3体を出して割り、Y を押した代わりに `PlayerStateGuardBreakAttack` へ。5Fごとに画面と log.txt を保存、音は0)。剣・バズーカとも、敵が地上のまま最後まで流れて倒れるのを撮って確認した。**実際に操作してガードを割っての確認はまだ**。Debug はビルドした。Release は exe が起動中だったのでリンクできていない。

### 2026-11-26 溜め中のエフェクトをゲームのフレームで段階ごとに出す(A2 を3つに分けた)
- ミサイルの予告円と同じ形。A2 を `A2_Charging`(吸い込み、続ける) / `A2_Done`(完了の瞬間に1回) / `A2_Charged`(溜まった後、続ける)に分けた。詳しくは `../EffectTools/ChargeHold/README.md`。
- `PlayerStateCharge`: `Phase`(Charging / Charged)。Enter で Charging を再生、`m_frame >= kChargeThreshold` で `ChangePhase(Charged)` → Charging を `StopRoot`(煙は自然に消える)・Done を1回・Charged を再生。両方を足元へついていかせ、Exit で両方止める。向きは Enter で決めた `m_effectRotY`。
- `AsyncData::ChargeChargingEffect / ChargeDoneEffect / ChargeChargedEffect`(System で読み込み・解放)。溜め中は F11 の案を使わなくなった。F の案の揺れは外した。
- Debug(x64)のビルドは通った。一時コードでデモで Y を120F押して撮り、吸い込み → 40F で十字の光 → 赤黒の瘴気 → 離すと溜め攻撃で消える、を確認した(`game_A2_phase.png`、一時コードは消した)。

### 2026-11-26 タイトルのロゴの血の垂れ(試したが元に戻した)
- 垂れが伸び切った後もずっと垂れ続けるように、`TitleLogoPS.hlsl` で滴を落とす形をいくつか試した(楕円の滴・ねばる滴・筋で落ちる・伸び続ける・ちぎれて短いふくらみから落ちる)。案のモックは `../tools/TitleDripMock/title_drip_mock.html`。
- どれもしっくりこなかったので、**`TitleLogoPS.hlsl` と `TitleLogoUI.h/.cpp` は git の版に戻した**(垂れは伸び切ったら止まる、最初のまま)。
- 分かったこと: 長い垂れが止まって残ると「つらら」に見える。尾を引く筋もつららに見える。白い点のつや・小さな丸い粒は水っぽく見える。

### 2026-11-26 スキル0(打ち上げ)に白い分身(Effekseer の GhostLaunch)
- 最初はコードで姿勢を写す版(PlayerAfterImage・AfterImagePS.hlsl)を作ったが、ユーザーの希望で**全部 Effekseer にして、コード版は消した**。
- `data/Effect/Skill/GhostLaunch.efk`(`AsyncData::GhostLaunchEffect`)。モデルは `data/Effect/Skill/Model/Ghost_AttackUp_01/04/07/10/14.efkmodel`、テクスチャは GhostDash と同じ `Texture/GhostNoise.png`。作業ファイルは `../EffectTools/GhostLaunch/GhostLaunch_v1/`。
  - 見た目はスキル1の分身(GhostDash の Ghost ノード)と同じ設定(ノイズで溶けて消える・青いふち)。
  - ノード `Ghost01〜14` はそれぞれ1体だけ出す。出るフレーム(GenerationTimeOffset)は 1/5/9/12/17、寿命22F。位置・回転は「生成時のみ」なので、出た場所に残る。
  - モデルは `tools/PlayerAnim/posemodel.exe` で `Attack_Up_01` の 1/4/7/10/14 コマを刀ごと 1/20 で書き出したもの(スキル0はアニメを0.8倍で流すので、出るフレーム ≒ コマ ÷ 0.8)。1つ約11MB。
- `PlayerStateSkillAttack`: SkillAttack0 の Enter で `PlayLaunchGhost`(20倍)、Update で毎フレーム `UpdateLaunchGhost`(プレイヤーの足元・`m_rotAngleY`。**180度ずらさない**。posemodel のモデルは GhostDash と違ってプレイヤーと同じ向き)。止めないので、ステートを抜けても出た分身は消えるまで残る。
- MCP の注意: `node_xml_set` でパスを相対(`Model/〜`)で入れると**保存で落ちる**(UriFormatException。エディタが閉じた)。パスは `param_set` に絶対パスで渡す。
- Debug x64 でビルドし、一時コードでステージ1のスタートでスキル0を出して撮影した(一時コードは消した)。踏み込みの後ろに分身が並び、溶けて消えるのを確認。**実際の操作で敵に当てたときの見え方はまだ**。早めにキャンセルすると、残りの分身は最後の位置に出る。

### 2026-11-26 地上弱スキル(LB+X)の入口と3段のつなぎ
- `AttackType::SkillAttack` → `SkillHeavyAttack`(2、地上強 LB+Y・空中スキル)、`SkillLightAttack`(7、地上弱 LB+X)を追加。敵がガードしない・ゲージが増えない・赤黒の風は両方スキル扱い。着地の衝撃(`ImpactSkillAttack`)は強だけ。
- `ComboChain01.csv` の 22〜24(地上弱スキル1〜3、attackType 7)、`ComboIndex::SkillLightAttack1〜3`。数値は仮(アニメ `Dodge_Combat_F`、入力の受付・キャンセルは -1)。
- `PlayerStateSkillAttack(player, AttackType)`。入口(Idle/Move/FastRun/Jump/Fall/PlayerStateAttack)は「LB を押しながら X → 弱、Y → 強」。空中の LB+X は `AirSkillAttack1`。次の段は弱なら LB+X、強なら LB+Y(`AttackInputCheck`)。`IsSkillComboIndex` に 22〜24。分身は GleamLight1〜3(`PlayGhostEffect`、20倍ではなく `kGhostDashScale` 30)。
- ゲージが足りずに LB+X/Y が通らないときは、そのまま下の普通の弱・強攻撃の判定に進む(Locomotion の5か所)。
- ビルド・リンクは通った(出力先を scratchpad にして確認)。**ゲームでの確認はまだ**(エフェクトがプレイヤーに追従して二重に進んで見えないか、段のつながるタイミング)。

### 2026-11-26 溜めのエフェクトを O4「黒から赤へ」にした
- 新しい案のモック: `../tools/ChargeHoldMock/charge_hold_mock2.html`(N1〜N10)と `charge_aura_mock.html`(オーラ O1〜O7)。ユーザーが O4 を選んだ。
- `EffectTools/ChargeHold/O4_Charging / O4_Done / O4_Charged.efkefc` を作り、`data/Effect/ChargeHold/O4_*.efk` に書き出した。`System.cpp` の `kCharge〜EffectPath` を A2 → O4 に変えただけ(コードの流れは同じ。A2 の .efk は残してある)。
- 溜め中は黒い煙だけ(16F・28F で濃くなる)、40F で赤が点火、溜まった後は黒＋赤の二層。詳しくは `../EffectTools/ChargeHold/README.md`。
- 一時コードで Y を自動で押して撮って確認した(`game_O4_phase.png`。一時コードは消した)。Debug x64 のビルドは通った。**実際に遊んでの確認はまだ**(明るい・暗いステージでの黒の見え方、赤で体が隠れすぎないか)。
- Git Bash の `timeout` を付けてゲームを起動すると exit 127 で起動しないことがあった(付けなければ動く)。
- (追記)溜まった後に赤い炎でプレイヤーが見えなかったので、煙と炎を体の左右だけに出すようにした(カメラ側に出さない)。体の輪郭の赤い光を強めた。撮り直して、どの段階でも体の真ん中が見えることを確認した。

### 2026-11-26 ステージセレクト・ポーズの選んでいる項目に動きをつけた(MenuUI)
- 案はモック `../tools/MenuSelectMock/menu_select_mock.html` で比べ、★おすすめ(1 文字が飛び出す＋3 バーが滑る＋6 光の帯、決定は 10a 白く光って抜ける)に決めた。`MenuUI` に入れたので、ステージセレクトとポーズの両方に効く。値は `MenuUI.cpp` 先頭。
  - バーが滑る: `SelectBarY()`。前の項目の位置から7Fで今の項目へ(`m_prevCursor`。まだ動かしていなければ-1で滑らない)。前の「10Fで左から伸びる・最初の4Fちらつく」はやめた。
  - 文字が飛び出す: `ItemTextOffsetX()`。選んだ項目は 10F のイーズアウトバックで +8px、外れた項目は 8F で元へ戻る。
  - 光の帯: バーの上を斜めの帯(`glow.png` を平行四辺形で加算)が 90F ごとに 24F で横切る。`SetDrawArea` でバーの中だけに描く。
  - 決定: `StartDecide()`。白く光って(4F)右へ 260 抜ける(5F〜14F)、ほかの項目は暗くなる。パネルの外へ出た分は描かない。
- ステージセレクトは A で `StartDecide` してから今まで通りフェードアウト(30F の間に演出が終わる)。ポーズは A で演出を 14F 見せてから `Decide`(`FadeOutUpdate` を待ちに使う)。Start・B でゲームに戻るときは演出なしですぐ。
- Release で一時コードでステージセレクトを撮り、滑る・飛び出す・光の帯・決定の動きがモックと同じに出ることを確認した(一時コードは消した)。Debug x64 のビルドは通った。**ポーズの画面での確認・実際に操作しての確認はまだ**。
- (11/26 追記)**弱スキルの分身が前へ大きく進んでプレイヤーから離れる件**: プレイヤーを分身に合わせて動かす案は入れたが、ユーザーの判断で消した。進む距離は CSV(22〜24 行の moveSpeedXZ など)で決め、エフェクトの中の前へ進む分をなくした(GleamLight1_v4 / 2_v2 / 3_v2、詳しくは `../EffectTools/GleamLight/README.md`)。エフェクトは今まで通りプレイヤーについていく(30倍、向きは180度回す)。ゲームでの確認はまだ。
- (追記)O4 をやめて **S1「足元の煙の渦」**にした(案は `../tools/ChargeHoldMock/charge_smoke_mock.html`)。`System.cpp` のパスを `S1_Charging/Done/Charged.efk` にした。溜め中は足元から煙が渦を描いて腰まで昇り、40F で煙の輪が地面を外へ広がり、溜まった後はくるぶしの高さの低い渦＋火の粉＋刀の赤い光。ゲームで撮って確認した(`../EffectTools/ChargeHold/game_S1_phase.png`)。実際に遊んでの確認はまだ。
- (11/26 追記)弱1・弱2の連鎖の数を減らした(弱1 4回・3Fおき、弱2 5回・2Fおき。GleamLight1_v5 / 2_v3)。`ComboChain01.csv` の当たるフレームは Excel で開かれていて直せていない(合わせるなら 22 行 `9;12;15;18` / `10;13;16;19`、23 行 `9;11;13;15;17` / `10;12;14;16;18`)。
- (11/26 追記)弱1・弱2の連鎖を**案A(立体的に斬る)**にした(GleamLight1_v6 / 2_v4。上向き・下向きの線を交互、少し曲げる)。モックは `../tools/SkillMock/skill_weak_chain_mock.html`。ゲームでの確認はまだ。
- (追記)S1 もやめて **W1「寄る波紋 → 弾ける」**にした(案は `../tools/ChargeHoldMock/charge_wave_mock.html`)。`System.cpp` のパスを `W1_Charging/Done/Charged.efk` にした。溜め中は地面の赤い輪が外から足元へ縮んで(後半は間隔が詰まる)足元が灯り、40F で赤と白の輪が外へ弾け、溜まった後は小さな輪がゆっくり外へ広がり続ける＋刀の赤い光。ゲームで撮って確認した(`../EffectTools/ChargeHold/game_W1_phase.png`)。実際に遊んでの確認はまだ。
- (11/26 追記)**弱1〜3のテンポを強スキルに寄せた**(全体をゆっくりに。弱1・弱2 ×2、弱3 ×1.5。GleamLight1_v7 / 2_v5 / 3_v3)。`ComboChain01.csv` の当たるフレームは Excel で開かれていて直せていない。合わせるなら 22行 `22;28;34;40` / `24;30;36;42`、23行 `22;28;34;40;46` / `24;30;36;42;48`、24行 `26;32` / `29;36`。エフェクトが長くなった(弱1・弱2 約90F)ので、endFrame・キャンセルのフレームも見直しが要る。ゲームでの確認はまだ。

### 2026-11-26 攻撃ごとにヒット時のカメラの揺れを決める(IsCameraShake / ShakePower)
- `ComboChain01.csv` の最後(slashEnd の後)に `IsCameraShake`(true/false)・`ShakePower`(low/high)を追加。今は全部 false・low。列が無い・空欄なら揺らさない。
- `ComboNode::isCameraShake / shakePower` → `CreateAttackCol`(通常・チャージ)で `AttackData` へ。`CharacterBase::ShakePower`(Low / High)。`ComboNodeType::IsCameraShake`(33) / `ShakePowerCol`(34)。
- `AttackCol`: 最初に当たったとき(必殺技以外)、true の攻撃だけ揺らす。low = 2.5 / 5F(前と同じ)、high = 6.0 / 10F(仮、.cpp 先頭)。**前は全部の攻撃で揺れていたので、今は CSV で true にしない限り揺れない**。ドロップ攻撃の着地の判定も揺れない。
- Debug(x64)でビルドは通った。ゲームでの確認はまだ。
- (11/26 追記)**弱1・弱2のエフェクトを作り直した**: 強スキルの `GhostDash3D` をもとに、原作の動き(弱1=斬り上げながら抜ける、弱2=向こうから袈裟に斬り返す)で分身の向きを決めた(GleamLight1_v8 / 2_v6。弱3は v3 のまま)。
  置き方も強スキルと同じ(`GetSkillEffectBasePos` に弱1・2を足して敵の位置、180°回すのは弱3だけ)。F9 の確認も弱1・2は正面300に出す。
  `ComboChain01.csv` の当たるフレームの目安: 22行 `4;10;16` / `6;12;18`、23行 `4;10;16;22` / `6;12;18;24`(まだ入れていない)。Debug x64 のビルドは通った。ゲームでの確認はまだ。
- (11/26 追記)弱1・弱2を**強スキルとほぼ同じ回りながら斬る形**にした(GleamLight1_v9: 逆回り・4体・上下±15°、2_v7: 144°の星形・5体・上下±25°)。当たるフレームの目安は 22行 `4;10;16;22` / `6;12;18;24`、23行 `4;10;16;22;28` / `6;12;18;24;30`(まだ入れていない)。ゲームでの確認はまだ。
- (11/26 追記)弱3は元のテンポの GleamLight3_v2 に戻して書き出した(v3 の1.5倍にゆっくりした版はやめた)。
- (11/26 追記)弱1・弱2の分身が上がって見えたので、弱1は水平・腰の高さ、弱2は斬り下ろしだけにした(GleamLight1_v10 / 2_v8)。ゲームでの確認はまだ。

### 2026-11-26 地上弱スキル1・2を空中スキルのテンポに合わせた
- ユーザーの指示: 地上弱スキル1・2のエフェクトを空中技(空中スキル・GhostDash)ぐらいのテンポで。弱3は今のまま。
- エフェクトのテンポ(6Fおきに1体が敵を斬り抜ける・1体40F残る)は弱1 v10・弱2 v8 で空中スキルと同じになっていた。ゲームでテンポが崩れていた原因を直した:
  - **ステートを抜けると分身をすぐ消していた**(`StopEffekseer3DEffect`)。弱1→弱2へ移る20Fで、弱1の4体目が斬り抜ける途中で消えていた。`PlayerStateSkillAttack::StopGhostEffect` で、弱スキル1・2の分身は止めずに手放す(出した分身は最後まで斬り抜けて消える)。Exit の時点では `currentComboIndex` が次の段になっているので、出したときの番号を `m_ghostComboIndex` に覚えておく。
  - `ComboChain01.csv` 22・23行: 当たるフレームを2Fおき → 分身が敵を抜けるフレーム(22行 `4;10;16;22` / `6;12;18;24`、23行 `4;10;16;22;28;34` / `6;12;18;24;30;36`)。endFrame 40、cancelFrame・actionCancelFrame は最後の分身が抜けた後(22行 24、23行 36)。
- 弱2のエフェクトを6体(空中スキルと同じ数)にした: `GleamLight2_v9`(1体ごとに150°・斬り下ろし -10〜-20°交互)。`data/Effect/Skill/GleamLight2.efk` に書き出した。弱1は v10(4体)のまま。
- 確認: Release(x64、出力は一時フォルダ)でビルド。一時コードでステージ1のプレイヤーの前に敵を出し、LB+X を3回自動で押して毎フレーム撮った(一時コードは消した)。弱1 25F → 弱2 37F → 弱3。分身が6Fおきに敵を抜けてヒットが同じ間隔で出ること、段が移っても前の段の分身が消えずに抜け切ることを確認(`../EffectTools/GleamLight/GleamLight2_v9/captures/game_weak12_sheet.png`・`game_weak123.mp4`)。**実際に操作しての確認はまだ**(手で押したときのつながり、血殺に入ったときに分身が残る見え方)。
- (追記)弱1・弱2が上すぎたので、分身の高さを少し下げた(エフェクトの Y 2.5 → 1.5、ゲームで30低い。GleamLight1_v11 / 2_v10、`data/Effect/Skill/GleamLight1・2.efk`)。一時コードで撮って、敵の腰あたりを抜けること・弱2の斬り下ろしが床に潜らないことを見た(一時コードは消した)。
- (追記)**弱3の着地の余韻を伸ばした**: エフェクトを GleamLight3_v4 にした(着地の白い残像 30F → 60F、地面の輪 18F → 30F、破片 35〜50F で長く浮く、放射の筋 16〜22F。詳しくは `../EffectTools/GleamLight/README.md`)。ゲームでは弱3のステートが終わる40Fでエフェクトを止めていて余韻が切れていたので、`StopGhostEffect` で弱3も止めないようにした。一時コードで撮って、プレイヤーのモデルが戻った後も着地から約45F残像・破片が残ることを見た(一時コードは消した)。


### 2026-11-26 血殺が始まったら斬ったときの風を消す
- `EnemyBase::PlayBloodSplash` の風(HitWind / SkillHit)の再生ハンドルを `EffectManager::AddHitWind` で覚える(終わった分は `Update` で外す)。
- `BattleManager::SetUltStart`(.h の中身を .cpp へ移した)で `EffectManager::StopHitWinds()`。必殺技・スキル血殺・Kingmech のトドメで、出ている風がその場で消える。血は消さない。
- Debug(x64)でビルドは通った。**ゲームでの確認はまだ**。

### 2026-11-27 トレーニングルーム(StageType::Training)
- ステージセレクトの6番目「トレーニング」。四角い部屋(40×40m)で、西の壁が壁走り、北東の縦穴を壁キックで登ると10mの足場、真ん中が広場。案は `../tools/TrainingMock/training_mock.html`。
- 部屋は Unity の `ninja_motion/Assets/Editor/TrainingRoomTool.cs` で作る(`BuildShotsExport` をバッチモードで。シーンは `TrainingRoomScene.unity`)。書き出しは `data/Stage/TrainingRoom/TrainingRoom(Col).mv1` と番号 007 の `WallZones` / `Lights` / `PhaseAreas`(空)。
- `AsyncData::TrainingRoomModel / TrainingRoomColModel`、`System::LoadStage` で読む・`ReleaseStage` で消す。StageInfo は壁ゾーン・敵の番号 7、夜のフォグ・空なし(屋内)。
- 敵の配置(Enemies007.csv)・フェーズの遷移表は無い。敵は設定メニューで出す(下の「トレーニングの設定メニュー」)。
- Release(x64)でビルドは通った。`-bench=600 -stage=5` で入って、部屋・明かり・HUD が出て、敵が攻撃してくるのを画面で確認した。**壁走り・壁キック・足場からの落下攻撃の確認はまだ**。
- (追記)**タイトルから直接入ると全体が暗い紫になっていた**: タイトルの街(`TitleCity`)が描き終わりにフォグを切るとき `SetFogStartEnd(1e8, 1e8)`(始まりと終わりが同じ)にしていたため、自作の頂点シェーダーで割り算が0になってタイトルのもやの色(22,12,32)が全面にかかったまま残っていた。
  ステージ1・列車は自分でフォグを設定し直すので治るが、フォグを使わないトレーニングには残った。`TitleCity` の切るときの終わりを `kFogOffEnd`(2e8)にした。
  - 一時コード(ベンチの前にタイトルと同じフォグの状態を作る)で、直す前は暗い紫・直した後は普通になるのを撮って確かめた(一時コードは消した)。タイトル → ステージセレクト → トレーニングの順で入っても直っているのをユーザーが確認した。
  - (明かりの置き方・区画の色を変えたのはこれとは関係なかったので元に戻した)

### 2026-11-27 トレーニングの設定メニュー
- 決めたことはリポジトリ直下の CLAUDE.md の TrainingMock の行(モックは `../tools/TrainingMock/training_mock.html`)。
- **Start でポーズの代わりに `Scene/TrainingMenuScene` を積む**(`SceneMain` の `m_training` があるとき)。開いている間はゲームが止まる。↑↓ 選ぶ、←→ / A で値を変える、A で実行、B・Start で閉じる。
  変えた設定は**閉じたときに反映して敵を出し直す**(右上に「● 閉じたときに反映して敵を出し直す」)。「敵を出し直す」「スタートに戻る」もその場で反映する。「トレーニング終了」でステージセレクトへ。
  - 項目: 敵の種類(刀/銃/バズーカ/混ぜる/ボス)・敵の数(1/3/5体)・敵の動き(立つだけ/ガード/攻撃する/通常)・倒したら(出し直す/そのまま)・敵のHP・自分のHP・ゲージ(無限/ふつう)。**値は項目名と重ならないように4文字まで**。
- 画面 `UI/Menu/TrainingMenuUI`(`PauseUI` を継承。項目の右に値、右上に説明)。そのため `PauseUI` の private を protected にし、`DrawDescription` / `DrawRecord` / `DrawPauseGuide` を virtual にした(ポーズの見た目は変わらない)。
- `Battle/TrainingManager`(SceneMain が持つ): 設定(`Settings`)から配置データを作り `EnemyManager::SpawnFromData`(新規)で出す。フェーズは使わない。
  - 場所: 広場の円の中心 (0,0,-200) のまわり。1体=中心、3体=プレイヤー側に開いた弧、5体=半径300の円、ボス=中心に Kingmech 1体。向きはプレイヤー側(180度)、Idle で出す。値は .cpp 先頭。
  - プレイヤーのスタートは (0,0,-1700) で北向き(`ReturnPlayerToStart`。入ったときもここ)。
  - 倒れたら(`GetIsLifeZero`)60F後に同じ場所に同じ種類を出し直す。暗殺・確殺の途中は待つ。
  - 自分のHP無限は毎フレーム `Player::RestoreHp`(倒れた後は戻さない。1発で最大HPを超えるダメージなら倒れる)、ゲージ無限は `MaxSkillGauge` / `MaxUltGauge`(どちらも Player に足した)。
- 敵の動き: `EnemyBase::SetTraining(TrainingAi, isLockHp)` / `UpdateTraining()`(`Character/Enemy/EnemyBaseTraining.cpp`。TrainingManager が毎フレーム呼ぶ)。
  ふつう以外は `m_isDebugStopAI` を立てて Idle から動かない(Enemy Debug の Stop AI と同じ)。ガードは Idle に戻ったら `EnemyGuard` に入れ直す。攻撃するは Idle に戻って90Fたったら、attackRange>0 の技からランダムに `DebugExecuteAttack`。敵のHP無限は毎フレーム HP を最大に戻す。
  - 前からある Enemy Debug の Lock HP・Loop はデバッグウィンドウを描いている間しか効かないので使っていない。
- `System::LoadStage(Training)` で全部の敵の種類を読む(`LoadEnemy` を全種類)。
- Release(x64)でビルドは通った。一時コード(コマンドラインで設定を入れる・メニューを開く。消した)で撮って、メニューの表示、刀3体・立つだけ、混ぜる5体・攻撃する、ボス・ガード が出ることを確かめた。
  **実際にパッドで操作しての確認(値の変更・閉じたときの反映・出し直し・スタートに戻る・終了・倒したときの出し直し・Kingmech を倒したときのトドメのムービー)はまだ**。
- 気になる所: 説明の折り返しで行の頭に「。」が来ることがある(`MenuUI::DrawWrapText` に禁則が無い)。

### 2026-11-27 トレーニングの設定メニューの値の見せ方・手触り
- 値: 選んでいる項目は ＜ 値 ＞ と、値の下に選択肢の数の点(今の位置だけ白く大きい)。値は項目ごとに一番長い選択肢の幅の枠の真ん中に置く(＜＞が値の長さで動かない)。＜＞は薄い赤で、ゆっくり外へ揺れる。
- 値を変えたとき(8F): 新しい値が押した向きから滑って入り、前の値は反対へ抜ける。押した側の ＜/＞ が外へ跳ねて白く光る。A で進めたときは右向き。
- まだ反映していない項目は、項目名の左(括弧と文字の間)に点(選んでいる行は白)。`TrainingMenuUI::ValueRow::isChanged`(今の設定と `TrainingManager::GetSettings()` を項目ごとに比べる)。
- 反映の伝え方: 右上の「● 閉じると反映する」をゆっくり明滅(前の文は枠からはみ出していたので短くした)。変えた設定があるとき、下の「戻る」が「反映して戻る」になる(ボタン説明は文字の幅で左から並べる)。
- 長押し: ↑↓←→ は押して20Fたつと6Fごとに進む(`TrainingMenuScene::IsRepeat`)。↑↓の長押しは端で止まり、端で回るのは押した瞬間だけ。
- UI へは `SetValues(std::vector<ValueRow>)`(文字・番号・数・一番長い選択肢・反映前か)、値が変わったら先に `StartValueChange(行, 向き)`。値は `TrainingMenuUI.cpp` 先頭。
- 音はまだ無い(ゲームにメニューの音の仕組みが無い)。
- Debug・Release(x64)でビルドは通った。一時コード(トレーニングに入って90F でメニューを開き、値を変えて撮る。消した)で、値の入れ替わり・点・反映前の印・ボタン説明を画面で確認した。**パッドで実際に操作しての確認(長押しの速さ・跳ねる量)はまだ**。
- (追記)**「敵の欠損」の項目を足した**(敵のHPの下。通常 / 必ず欠損 / 欠損しない。「欠損しない」が5文字なので、値の右端を408・＜＞を半角にして項目名と重ならないようにした)。`TrainingManager::Settings::partBreak` → `EnemyBase::SetTraining(ai, isLockHp, TrainingPartBreak)`。
  `EnemyBase::OnDamage` の部位破壊の判定で、必ず欠損=ダメージが通れば技の部位破壊率に関係なく取れる、欠損しない=取れない、通常=今まで通り確率。ボス(R0/R1/Kingmech)は自分の OnDamage なので効かない。
  - (11個で枠からはみ出したので一度は項目の間隔を詰めたが、下の「敵を出し直す」「スタートに戻る」を消して9個になったので元の44に戻した)
  - Debug・Release でビルドは通り、一時コードで一覧が枠に収まること・説明が読めることを画面で確認した(消した)。**実際に必ず欠損/欠損しないで斬っての確認はまだ**。
- (追記)メニューの値の「ふつう」を全部「通常」にした(敵の動き・敵のHP・自分のHP・ゲージと、敵の動きの説明)。
- (追記)**「敵を出し直す」「スタートに戻る」の項目を消した**(`MenuItem::RespawnNow / ReturnStart` と Decide の分岐)。項目は 敵の種類・敵の数・敵の動き・倒したら・敵のHP・敵の欠損・自分のHP・ゲージ・トレーニング終了 の9個。変えた設定は今まで通り閉じたときに反映して敵を出し直す。`TrainingManager::ReturnPlayerToStart` は入ったときに使うので残っている。
  - 値は項目ごとの枠の中で右そろえにした(長い選択肢がある「敵の欠損」だけずれて見えたため)。選択肢の点は値の文字の下の真ん中。
- (追記)**設定を変えて閉じたら、暗くしてシーン(SceneMain)ごと作り直す**ようにした(床の血・画面の血・エフェクト・死体・カメラもまとめて最初に戻るように)。変えていなければ今まで通りすぐ閉じる。
  - `TrainingMenuScene::Close` → `ResetUpdate / ResetDraw`(メニューを消して30Fで暗くする) → `ResetScene<SceneMain>(StageType::Training, std::nullopt, 設定)`。新しい SceneMain は渡された設定で `TrainingManager::Init` し、30Fで明ける(`SceneMain::m_trainingSettings`)。プレイヤーはスタートに戻る。`TrainingManager::Apply` は消した。
  - **SceneMain の中から自分を ResetScene してはいけない**: `SceneController::Update` は今のシーンのコピーを持って Update を呼ぶので、古い SceneMain のデストラクタ(`CollisionManager::Terminate` など)が新しいシーンの Init の**後**に走る。最初そうしたら、プレイヤーの当たり判定が消されて位置が更新されず、モデルが原点に描かれた。上に積んだシーン(ゲームオーバーと同じ)から作り直すこと。リザルトへの遷移(`SceneMain::FadeOutUpdate` の `ResetScene<ResultScene>`)は同じ形だが、リザルトは SceneMain の物を使わないので今は困っていない。
  - 一時コード(入って60Fでメニューを開き、敵を5体にして閉じる。消した)で、暗くなる・明ける・敵が5体になる・プレイヤーがスタートに描かれることを Release で撮って確認した。Debug・Release でビルドは通った。**パッドで実際に操作しての確認はまだ**。
- (追記)**値の枠を全部の項目で同じ幅にした**(前は項目ごとにその項目のいちばん長い選択肢の幅で、行によって `<` の位置が違った。点も今の値の文字の真ん中に並べていたので、値を変えるたびに左右に動いた)。
  - `TrainingMenuUI::SetValueSlot(いちばん長い文字)` でメニュー全体で1つの幅(`ValueRow::widest` は消した)。値の文字と選択肢の点は枠の真ん中(点は値を変えても動かない)。
  - トレーニングは全部の選択肢でいちばん長い物(コンストラクタで探す)、カメラ設定(`CameraOptionScene`)は「オフ」。
  - 5文字の「欠損しない」に合わせると `<` が長い項目名(敵の種類・自分のHP など)に重なったので、**「欠損なし」(4文字)にした**。選択肢は4文字までにすること。
  - Release で撮って、全部の行で `<` `>` の位置がそろい、項目名と重ならないことを確認した。

### 2026-11-27 SoundManager を 2026_summer_refactoring から持ってきた
- `Sound/SoundManager.h/.cpp`(元は `2026_summer_refactoring/Source/2026_summer/Sound/`)をコピーし、vcxproj/filters に登録。ヘッダーに `#include <vector>` を足し、`Init` の TitleBGM の assert をコメントアウトした。音のデータ(`data/Sound/`)はまだ入れていない(読めない音はハンドルが -1 で、鳴らしても何も起きない)。
- `System` の `GetSoundManager()` / `m_soundManager` / `m_soundManager.Update()` のコメントを外した。`Application::Init` の最後で `Init()`。
- 鳴らす所(Player・攻撃・移動などの `PlaySE` / `PlaySELoop` / `StopSE`)はまだコメントアウトのまま。BGM もまだどこからも鳴らしていない。F3 のミュートは F3 が敵のデバッグ表示と同じなのでつないでいない。
- 音の名前は summer のゲームのまま(マスコット・カメラのシャッターなど、このゲームに無い物も読む)。
- Debug(x64)でビルドと `-bench=120` の起動・終了は通った。

### 2026-11-27 ポーズにカメラ設定(感度・左右反転・上下反転)
- 設定は `Camera/CameraOption.h/.cpp`(`sensitivity` 1〜10・5が今までの速さ、`isInvertX` / `isInvertY`)。`System::GetCameraOption()` で取る。ファイルには保存しない(ゲームを閉じるまで)。
  名前は `CameraSetting()`(カメラの仮想関数)・`ApplyCameraSettings()` とぶつからないように CameraOption にした。
- 反映: `PlayerFollowCamera::InputRightStick`。XInput を直接読むのをやめて `Input::GetRightStickInput()` を使う。傾けた量に関係なく一定の速さはそのまま、速さに `GetSpeedRate()`(感度/5)、向きに反転の符号を掛ける。
  フォトモード(開発用)・ロックオンの切り替え・BattleSmoothCamera の戻る判定には掛けていない。
- 画面: `Scene/CameraOptionScene.h/.cpp`。ポーズの2番目「カメラ設定」で上に積む(決定の演出なし)。見た目は `TrainingMenuUI`。←→で変えるとすぐ反映、A は反転の切り替えと「戻る」、Start・B でポーズへ。
  積んでいる間はポーズのUIを描かない(`PauseScene::m_isChildOpen`)。長押しの `IsRepeat` は TrainingMenuScene と同じものを持っている。
- トレーニング(Start で設定メニュー)からはまだ開けない。
- (追記)`TrainingMenuUI`: 選択肢が `kPipMaxNum`(5)より多い項目は、点の代わりに枠の幅のバー(今の位置まで塗る)を描く(感度の10個の点がはみ出していた)。値の幅は `SetValueSlot`(全項目共通)で、カメラ設定は「オフ」。撮影で確認した。
- Debug(x64)でビルドは通った。**ゲームでの確認はまだ**。

### 2026-11-27 プレイヤーの蹴り上げのモーション(→ 同じ日の下の欄で作った)
- NG4 の録画(学校のPCの `Videos/画面録画/画面録画 2026-11-27 162908.mp4`)の蹴り上げをまねたアニメを `Player03.mv1` に足す。録画は家のPCに無いので、コマを並べた画像を `../tools/PlayerAnim/ref_kickup/` に置いた(`kick_A_2.0s.jpg` は録画の2.0秒〜・`kick_B_6.8s.jpg` は6.8秒〜。どちらも15コマ/秒で左上から右へ)。
- 動き(約1.2〜1.5秒): 敵にくっついて少ししゃがむ → 片脚を下から真上へ振り上げて敵を蹴り上げる(ここで当たる) → その勢いで後ろへ宙返りして離れる(空中 約0.5秒) → しゃがんで着地して立つ。サマーソルトのような形。
- 作り方の見込み: `Boss_LeapSlash` と同じく Unity の `PlayerAnimTool.cs` で今あるクリップをつなぐ(手順は `../tools/PlayerAnim/README.md`)。
  - 後ろ宙返りは、プレイヤーにもう入っている `Ninja_Acrobatic_Backflip` を使えそう。
  - 脚を真上に振り上げる部分の材料が無い(今のプレイヤーのアニメに蹴りは無い)。Unity のアセットに蹴りのクリップがあれば使い、無ければ太もも・すね(`thigh_r` / `calf_r` など)の回転をコードで付ける。
  - 跳ぶ高さ・後ろへ下がる距離はアニメに入れず、ゲームの移動(ComboChain の moveSpeed など)で付ける。
- 当てる先: `ComboChain01.csv` の最後に足した「切り上げ攻撃2」(index 27。中身は切り上げ攻撃(7)のコピーで、まだどこからもつながっていない)。animName をこのアニメにする。

### 2026-11-27 切り上げ攻撃2(index 27)の上昇を見た目から消す
- `PlayerStateAttack.cpp` の `kRootMotionCancelComboIndexUp2`(27)。切り上げ攻撃(7)と同じく `RootMotionCancel::Up` を掛ける(前は 7 だけで、27 はアニメの上昇がそのまま見えていた)。
- まだうまくいかない所はCSVの値: `moveSpeedY` 10 だと上昇が約10フレームで終わり、判定は上昇中しか出ない(attackColStart/End を使わない)ので振る前に消える。`ノックバックするY` 0 で敵が浮かず、次の弱は空中弱5に変わる。`moveSpeedXZ` -20 で敵から離れる。蹴り上げのアニメができたら決め直す。
- Debug(x64)のビルドは通った(出力は scratchpad)。ゲームでの確認はまだ。

### 2026-11-27 蹴り上げ(Kick_Up)と回転斬り上げ(Spin_RiseSlash)のアニメを Player03.mv1 に入れた(家のPC)
- Unity の `PlayerAnimTool.cs` で作った(作り方・つなぎ方は `../tools/PlayerAnim/README.md` の表)。`Player03.mv1` のアニメ 97→99(メッシュ・三角形は同じ、今までのアニメの差は最大 0.013。`Run_Combat_to_Run` の親指だけ 3.1 は前から)。
- アニメCSV(`Player01Anim.csv`)に `KickUp,Kick_Up` / `SpinRiseSlash,Spin_RiseSlash` を足した。
- `Kick_Up`(32F): しゃがみ → 9F で右脚が真上(当たる所)→ 後ろへ宙返り → **着地せず空中の構えで終わる**(ユーザーの指定。着地まで入れると足元が地上に見えたため)。空中は立った高さで、跳ぶ高さ・後ろへ下がる距離はゲームで付ける。
- `Spin_RiseSlash`(34F): 沈む(〜4F)→ 刃を下げる(〜7F)→ 横2回転しながら斬り上げ(7〜18F)→ 振り抜いたまま止まる。上がる高さはゲームで付ける。
- 動かして見るツール `../tools/PlayerAnim/animplay.exe` を作った(刀つきで横・前・斜め上をループ再生)。確認の画像は `../tools/PlayerAnim/preview/`。
- `ComboChain01.csv`: 切り上げ攻撃2(index 27)の animName を `Kick_Up` に。**切り上げ攻撃3(index 28)を足した**(切り上げ攻撃(7)のコピーで animName だけ `Spin_RiseSlash`。まだどこからもつながっていない)。どの入力からつなぐかはユーザーが決める。コードは変えていない(CSV は行を順に読むだけ)。
- まだ: 27・28 の moveSpeed・判定のフレームなどはアニメに合わせて決め直す(28 は回転ごとに判定を2〜3つ)。28 の上昇はアニメ側で消してあるので RootMotionCancel は要らないはず。ゲームでの確認はまだ。

### 2026-11-28 上昇攻撃のエフェクト(踏み切りを作った・足の軌跡はこれから)
- 案のモック `../tools/RiseAttackMock/rise_attack_mock.html` から決めた: **切り上げ(7)・回転斬り上げ(28)=踏み切り、蹴り上げ(27)=足の軌跡**。
- 踏み切りのエフェクト `data/Effect/Move/RiseTakeoff.efk` を作った(元は `../EffectTools/RiseTakeoff/RiseTakeoff_v1/`)。JumpKick と同じく 1/20 で作ってあるので scale 20、足元(`m_rb.m_pos`)に出す。約22Fで消える。**まだ読み込み(System の AsyncData)も再生のコードも無い。ゲームでの確認はまだ**。
  - 出す所の目安: `PlayerStateAttackBase` の上下差ありの移動で、`moveStartFrame` に達して上昇が始まる最初のフレーム(`node.moveSpeedY > 0` で `m_isGround = false` にしている所)で1回だけ。27 には出さない(足の軌跡にする)。
- 足の軌跡: ジャンプの `Player::m_footTrail[2]` がそのまま使える(`Player::Update` で毎フレーム false、出したいステートの Update で `SetFootTrailEmitting(true)`)。27 の間だけ、アニメの 4〜16F くらいで true にする。左右両足に出るので、右足だけにするなら `m_footTrail[1]` だけ `SetEmitting(true)`(1が右)。
- (追記)**ゲームに入れた**: `AsyncData::RiseTakeoffEffect`(System で読み込み・削除)。`PlayerStateAttack::UpdateRiseEffect`(Update で毎フレーム): 7・28 は `GetNowFrame() >= moveStartFrame` になった最初のフレームに足元(`m_rb.m_pos`、向きは `m_targetVec`、scale 20)で1回だけ踏み切りを出す(Enter で地上にいたときだけ。上昇が始まると床から離れるので Enter で `m_isRiseTakeoffPlayed = !IsFloor()`)。27 はアニメの 4〜16F の間 `SetFootTrailEmitting(true)`(ジャンプと同じ足の軌跡・両足)。値は `PlayerStateAttack.cpp` 先頭の `kRiseTakeoff〜`・`kKickUp〜`。Debug(x64)のビルドは通った(出力は scratchpad)。**ゲームでの確認はまだ**(27・28 はまだどこからもつながっていない)。

### 2026-11-29 スキルのボタンUI(LB＋X 弱 / LB＋Y 強)のデザインと画像
- デザインはモックで決めた(`../tools/SkillButtonMock/`、経緯はリポジトリ直下の CLAUDE.md の SkillButtonMock の欄)。**今の決定: アイコンは P22 矢印(弱=白青の地に前へ重なる3つの矢じり＋斬撃、強=赤い地に上へ重なる3つの矢じり)、並べ方は L1 リリンク風**(左下の十字。X・Y の場所にいつも丸いアイコン、まわりの輪にスキルゲージ(1回分=`GetSkillCost()`)がたまる、足りないときは暗く＋円形の暗い幕、たまった瞬間に光の輪、LB を押している間はアイコンが 1.12 倍で明るく・A・B は暗く、真ん中に LB)。前に決めた菱形の板・色 K7・墨がにじむ動きは使わない。
- **画像を作った**(`data/UI/HUD/`): `skill_weak.png`・`skill_heavy.png`(72px、アイコン)/ `skill_ring.png`(90px、白い輪。ゲージ用、アイコンの外にぴったり付く)/ `skill_glow.png`(128px、白い光の輪。加算用)/ `skill_disc.png`(72px、白い丸。暗い幕用)。どれも透明な背景で、描く一番大きい大きさで書き出した(GPU で縮めると荒くなるため)。
  - 作り直しは `../tools/SkillIconGen/MakeSkillIcon.ps1`(`skill_icon_parts.html` を Edge のヘッドレスで撮る。`-Parts weak` のように一部だけ作れる)。絵は `skill_icon_mock.html` の P22 と同じコード。
- **ゲームに入れた**: `UI/HUD/SkillButtonUI.h/.cpp`(UIBase 継承・Front、vcxproj/filters に登録)。`UIManager::InGameInit` で PlayerHUD の直後に登録。
  - 十字の真ん中は設計座標 (150,590)、真ん中から各ボタンまで 64。X=弱のアイコン、Y=強のアイコン、B・A は今のボタン画像、真ん中に LB。値は .cpp 先頭。
  - 消え方は PlayerHUD と同じ(トドメ・エンディング・イベント中は出さない)。動きは実フレーム。
  - 輪: 黒い輪(たまっていない所)の上に `DrawCircleGaugeF` で色の輪(弱=水色・強=赤、足りないときは灰色)。割合はゲージ ÷ `GetSkillCost()`。
  - 足りないとき: アイコンを暗く(明るさ110)、足りない分を `skill_disc` の円形の暗い幕で隠す。1回分たまった瞬間は光の輪が広がる(36F)。
  - LB(`Input::IsPressed("LB")`)を押している間: 8F でアイコン・輪・光が 1.12 倍、光が強く脈打つ、A・B は暗く、LB は明るく。
  - 確認: Debug x64 のビルドは通った。一時コードでトレーニングに入り、ゲージ不足・たまった瞬間・使える・LB 中の4つを撮った(`../tools/SkillIconGen/game_states.png`・`game_lb.png`。一時コードは消した)。**実際にコントローラーで LB を押す・スキルを使ってゲージが減るところはまだ見ていない**(今のコードは `Player::AddSkillGauge` が「一旦100のまま」で何もしないので、ゲージは減らない)。
  - 注意: `-bench` でステージに入ると、始めの操作説明(TutorialScene)が積まれて更新が止まる。トレーニングは始めにイベントがあり、その間は HUD が隠れる。
- (追記)**スキルでないほう(A・B・真ん中)は前に決めた十字に戻した**(ユーザーの指示): A・B の下に赤黒(K7)の菱形の板(`DrawPlate`)、ボタンの間の斜めの線(`DrawDividers`)、真ん中に銀の家紋(`DrawKamon`。LB 中は LB の印と入れ替わる)、B の右に「避」・A の下に「跳」(`DrawLabels`、`UIFont`・縁つき。LB 中は消える)。X・Y はスキルの丸いアイコンのまま(板は敷かない)。LB 中に A・B のボタンを暗くするのはそのまま。図形は `DrawQuadrangleAA` / `DrawLineAA` で描いている(画像は使わない)。値は .cpp 先頭。
  - 確認: Debug x64 のビルドは通った。一時コードでトレーニングで撮った(`../tools/SkillIconGen/game_ready.png`・`game_lb.png`。一時コードは消した)。斜めの線は暗い色なので、暗い床の上ではほとんど見えない。
- (追記)**X・Y も普段は前に決めた十字にして、LB を押している間だけスキルの丸いアイコンにした**(ユーザーの指示)。
  - 普段: 4つとも赤黒の菱形の板＋ボタン(X・Y は `X.png`・`Y.png` を 96px 相当)＋字(X の左「弱」・Y の上「強」・B の右「避」・A の下「跳」)、真ん中に家紋。スキルのゲージは出さない(左上の HUD にある)。
  - 切り替わりは前に決めた **M3 墨がにじむ**(`m_lbRate` を進みとして使う。押すとき16F・離すとき10F、`kInkInSpeed` / `kInkOutSpeed`): X・Y のボタンが薄くなりながら縮み(墨に沈む)、後ろに黒い墨(`DrawInkBlot`、`skill_disc` を少しずつずらして重ねる)が広がって消え、スキルのアイコンが 0.35 倍から行き過ぎて 1.1 → 1.0 に、出始めはずらした写しを重ねてぼかす(`kInkBlur`)。字は先に消え、家紋は LB に、A・B は暗くなる。
  - 確認: Debug x64 のビルドは通った。一時コードでトレーニングで普段・押した途中2コマ・出きった所・離す途中を撮った(`../tools/SkillIconGen/game_ink.png`。一時コードは消した)。墨のにじみは控えめで、ゲームの大きさだとあまり目立たない。コントローラーでの確認はまだ。
- (追記)**スキルのアイコンを丸から菱形にした**(ユーザーの指示。ボタンの板と同じ形)。`../tools/SkillIconGen/skill_icon_parts.html` を菱形で描くように直して `MakeSkillIcon.ps1` で5枚とも書き出し直した: `skill_weak/heavy`(菱形の地・銀の菱形の縁、矢じりは少し小さめ)/ `skill_ring`(菱形の線)/ `skill_glow`(菱形の線をぼかした光)/ `skill_disc`(白い菱形。暗い幕と墨に使う)。大きさ・ファイル名は前と同じなので、コード(`SkillButtonUI`)は変えていない(ゲージは `DrawCircleGaugeF` で角度ごとに切るので菱形でもそのまま使える)。
  - 確認: Debug x64 のビルドは通った。一時コードでトレーニングで撮った(`../tools/SkillIconGen/game_ink.png`。一時コードは消した)。モックの `skill_icon_mock.html` の P22 は丸のまま。

### 2026-11-29 必殺技状態のゲージを時間で減らす
- LT で必殺技状態に入っても、ゲージをすぐ0にしない。発動中は `Player::UpdateUltDrain`(LT の処理の直後)で満タンから20秒(`kUltDrainFrame`、タイムスケールを掛ける)で減り、0になったら `EndUlt`(`m_isUltimating=false`・ゲージ0)。
  - 専用必殺技(`PlayerStateUlt`)の間は減らさない。`PlayerStateUlt::Exit` とデバッグの RT も `EndUlt`。
  - 発動中は `AddUltGauge` で増えない。トレーニングの「ゲージ無限」は毎フレーム満タンにするので、その間は終わらない。
- `UltGauge` を float にした(`AddUltGauge(float)` / `GetUltGauge()` も float)。`AttackCol.cpp` の `kUltGaugeGainPerHitNormal`(0.7)は int で0になっていたので float にした → **通常攻撃でもゲージが0.7ずつたまるようになった**(前は0)。`kSkillGaugeGainPerHit`(1.5)は int のまま(1)。
- HUD: 発動中は満タンの点滅(`UltGauge_circle`)を出さない。表示は今まで通り `Follow` で追いかける。
- 発動中の UI のエフェクトはモック(`../tools/UltActiveMock/ult_active_mock.html`)で **U7 血の渦＋U4 燃える先** に決めて入れた(下の「必殺技の発動中のゲージの演出」)。
- Debug x64 のビルドは通った。**ゲームでの確認はまだ**。

### 2026-11-29 必殺技の発動中のゲージの演出(血の渦＋燃える先)
- `PlayerHUD` の必殺技ゲージだけ。`m_ultActiveRate`(0〜1)を `UpdateUltActive` で `GetIsUltimating()` を見て入り12F・戻り15F(実フレーム)で動かし、これで全部の効き具合を決める。値は `PlayerHUD.cpp` 先頭の `kUltActive〜` / `kSwirl〜` / `kTip〜` / `kEmber〜`。
- 赤く染まる: 青の画像の上に赤い版を `m_ultActiveRate` の濃さで重ねる(`DrawUltTinted` / `DrawUltGaugeTinted`。加算の層は青と赤の強さを分け合う)。対象は 紋章(`kUltActiveTintBase` で切れる)・縄(暗い所・たまった所)・にじむ光・先の光。
- 血の渦: `hud_ultswirl.png`(半径84・長さ1ラジアンの弧の筋)を9本、加算で輪の外に反時計回りに回す。紋章の後・縄の前に描くので、輪の外にはみ出した分が見える。
- 燃える先: 減っていく先に赤い光と白っぽい芯、火の粉(最大32個の配列 `m_embers`、1Fに0.75個、30Fで外へ散って少し落ちる)。画像は白い点 `hud_ultdot.png` に `SetDrawBright` で色を付ける。黒い輪の後(一番手前)。
- 残りが25%を切ると、渦と炎だけ明滅する(`kUltUrge〜`。色は明滅しない)。
- 画像は `../tools/HudGen/MakeUltActive.ps1` で作る(`UltGaugeColor_red` / `hud_ultglow_red` / `hud_spark_red` / `UltGaugeBase_red` は今の画像の色相を回したもの(モックの CSS の hue-rotate(140deg) saturate(1.6) と同じ計算)、`hud_ultswirl` / `hud_ultdot` は描いたもの)。**今の輪の画像を作り直したら、このスクリプトも流す**。
- 確認: Debug・Release(x64)のビルドは通った。一時コードでデモステージ(`-bench -stage=1`)で発動させて撮った(`../tools/UltActiveMock/game_sheet.png`。発動前・入り・発動直後・残り約85%/50%/少し/ほぼ0・終わった後)。一時コードは消した。**実際に LT で発動しての確認・血殺の演出(赤い画面)と重なったときの見え方はまだ**。火の粉はゲームの大きさだと小さめ。
- 気づいたこと: `-bench -stage=2`(列車)は始まってすぐ SceneMain の更新が止まる(上に別のシーンが積まれている様子。チュートリアルかも)。撮るときはデモ(1)を使った。

### 2026-11-29 銃兵・バズーカ兵の色を橙にした(剣士はそのまま)
- 今まで剣士・銃兵・バズーカ兵は同じ白と青のテクスチャ(Meshy で作った `sasakiPlayer.fbm/Meshy_AI_9a8f….png`)だった。銃兵とバズーカ兵(どちらも体は `EnemyGun.mv1`)だけ、青い所を橙にした画像に替えた。
- 案は `../tools/EnemyTexture/gunner_texture_compare.png`(今 / 1 赤 / 2 橙 / 3 緑 / 4 暗い鎧＋橙 / 5 Meshy の塗り直し)。**2 橙に決定**。5 は Meshy の Retexture API(元の UV のまま)で作った(10クレジット)。
- 画像: `data/Enemy/EnemyGun/Gunner_Body.png`(体)と `data/Enemy/Part/Gunner/Gunner_Body.png`(左腕・頭。同じ画像)。`../tools/EnemyTexture/Recolor.ps1 -Hue 28 -SatRate 1.1 -ValRate 1.05` で元の画像の色相 170〜250° の所だけ回したもの。
- mv1: `EnemyGun.mv1` と `Part/Gunner/LeftArm.mv1` のテクスチャのパスを替えた。`Part/Gunner/Head.mv1` は剣士の頭(`Part/Swordman/Head.mv1`)の色違いとして新しく作った。
  ツールは `../tools/EnemyTexture/retarget.exe`(`MV1SetTextureColorFilePath` でパスだけ替えて圧縮なしで保存)。**画像のパスは mv1 のある場所からの相対で保存されるので、元の mv1 は出力と同じフォルダに置いてから流す**。アニメは前の mv1 と全部同じ(animcmp で差0)。
- コード: `AsyncData::EnemyGunnerPartHeadModel` を足し、`System::LoadEnemy` の Gunner / Bazooka で読む。`EnemyGunner` / `EnemyBazooka` の頭をこれにした。
- 確認: Release(x64)のビルドは通った。`-bench=300 -stage=3` は正常に終わった。DxLib の標準の描画で体が橙になるのは撮って見た。**ゲームの中(LitModelPS)での見え方・部位破壊で落ちる頭と腕の色はまだ見ていない**。
### 2026-11-29 列車のエンディングの始まりに翼を出す
- ユーザー:「最期のキングメッカを倒した後の演出は最初の時、羽をだすようにして」。
- `Player::SetEventWing(bool)`(`m_isEventWing`): 必殺技状態でなくても血の翼(`BloodWing`)を出す。出すときは必殺技状態でなければ発動の演出(`StartBloodWingActivate`)から。`BloodWingUpdate` は `m_isHidden` のときも翼を消すようにした。
- `TunnelEnding`: Wait でトドメの演出・血殺が終わった最初のフレームに `SetEventWing(true)`(`m_isWingShown`)。Gaze が終わってカメラが引く(歩けるようになる)ところで `SetEventWing(false)`。スキップ・デストラクタでも消す。
- 確認: Release(x64)でビルドが通った。`-bench=1250 -stage=2 -ending` を15Fおきに撮った(一時コード・消した): 始まってすぐ発動の演出 → 翼のまま出口へ → 白い霧・見上げる間も翼 → カメラが引いたところ(約900F)で消える。**実際にキングメッカを倒しての確認はまだ**。
- (追記)確認用に、ボスの Enemy Debug ウィンドウ(F2)の Kingmech の欄に **「HP 1」ボタン**(`BossEnemyKingmech::DrawDebugWindowExtra`)を足した。押すと HP が1になり、次の一撃でトドメに入る。Lock HP が入っていると戻る。
- (追記)ボスの HP を1にするのは **H キー**でもできる(`BossEnemyKingmech::Update`、Debug・Release どちらでも。Lock HP のときは F2 の画面を出していると戻る)。
- (追記)**十字の左上に「LB の板」を足した**(前に決めた追加の物。ユーザーの指示)。`SkillButtonUI::DrawLbPlate`: 真ん中から左上へ縦横92(設計座標)に、赤黒の小さな菱形の板(半分の対角線22)と LB の印。普段は印を薄く(115)、LB を押している間(墨がにじむ進み `m_lbRate`)は印が濃くなり、縁が赤く(2px)、後ろに赤い光(`skill_glow`)。真ん中の家紋が LB に替わるのはそのまま。値は .cpp 先頭の `kLbPlate〜`。
  - 確認: Debug・Release x64 のビルドは通った。一時コードでトレーニングで普段と LB 中を撮った(`../tools/SkillIconGen/game_lbplate.png`。一時コードは消した)。
- (追記)**ボタンを押した瞬間、その所の板が光るようにした**(ユーザーの指示)。X・Y・A・B・LB を `Input::IsTriggered` で見て `m_press[]` を1にし、15F で0へ(`kPressDecay`)。`DrawPressFlash`: 板の形の光(`skill_glow` を板の大きさに合わせて加算、少し広がりながら消える)＋板の縁を明るい線で。色は X=水色・Y=赤・A・B=淡い桃色・LB=赤。押した瞬間はボタン(LB 中はスキルのアイコン)が最大 1.15 倍に跳ねてすぐ戻る(`Pop`)。左上の LB の板も同じく光る(真ん中の LB の印は跳ねない)。値は .cpp 先頭の `kPress〜`。
  - 確認: Debug・Release x64 のビルドは通った。一時コードで「押した」ことにしてトレーニングで撮った(`../tools/SkillIconGen/game_press.png`。左=X と A、右=LB 中に Y と LB。一時コードは消した)。コントローラーで実際に押す確認はまだ。

### 2026-11-29 剣兵の剣を別のモデルに切り出した(Sword.mv1)
- `data/Enemy/Part/Swordman/Sword.mv1`(228三角形・骨なし、テクスチャは同じフォルダの `sasakiPlayer.fbm`)。武器を奪う演出で、試作の刀(プレイヤーの刀の複製)の代わりに使える。**まだコードからは使っていない**。
- 元は Enemy.mv1 のフレーム `Paladin_J_Nordstrom.001`(剣のメッシュ)。骨 `mixamorig:Sword_joint`(右手の子)に100%ついている。
- 頂点は Sword_joint の空間(回転だけ)・原点は Sword_joint。刃は -Z(約81)、柄頭は +Z(約20)。回すときの中心は `VGet(-6.104f, -0.666f, -30.365f)`。
- 手に重ねる: `MV1SetMatrix(剣, MV1GetFrameLocalWorldMatrix(敵, Sword_joint))`(敵の大きさも入っている)。敵の剣は `MV1SetMeshVisible` で `.001` のフレームのメッシュを消す(試作の `SetEnemyWeaponHidden` はフレームごと消している)。
- 作り方・確かめ方は `../tools/EnemySwordExtract/README.md`。3つのアニメで、元の剣を消して切り出した剣を重ねた絵が元と同じになるのを確認した(`verify_*.png`)。
- (追記)試作の奪った剣(`[GBSteal]` の `GuardBreakSteal`)を Sword.mv1 に差し替えた(前はプレイヤーの刀の複製)。`MV1LoadModel` で直接読んでいる(試作なので AsyncData には足していない)。飛んでいる間は剣の真ん中を中心に回す。Debug・Release のビルドは通り、`GBSTEAL_AUTO=sword` の自動テストで左手に青い剣を持って投げ、剣兵が死ぬのを撮って確認した。
- 本番の「奪える武器」を自分で書くための手順は `../進捗/note_奪える武器の実装手順.md`(全体の流れ・役割の分け方・手順1〜9の骨組みと TODO・なぜそう書くか)。

### 2026-11-30 奪える武器(本番)手順2-1〜2-3 まで(ユーザーが書いている)
- 手順は `../進捗/note_奪える武器の実装手順.md`。**次は手順2-4(`Player` の `m_stolenWeapon` / `ReceiveStolenWeapon` / `HasStolenWeapon`、Update・Draw で武器を回す)から**。その次が2-5(`EnemyBase` の `CreateStolenWeapon` / `OnStolenWeaponHit` / `OnStolenWeaponReturned`)。
- できているもの(`Character/Player/StolenWeapon/`、vcxproj/filters に登録済み):
  - `StolenWeapon.h/.cpp`: `UseWeaponProfile`(構造体)、基底 `StolenWeapon`(Phase、`Update` で `m_frame` を進めて Phase ごとに分ける、`Use`・`ReturnToOwner`・`ChangePhase`、`m_modelHandle = -1`、デストラクタでモデルを消す)。
  - 中間クラス(ThrowWeapon / ShootWeapon)は作らないことにした(11/30。投げる武器が3つになったらまとめる)。3つの武器は `StolenWeapon` を直接継承: `SwordmanSwordWeapon`(OnUse・UpdateUsed・CalcThrownMatrix・Draw まで書いた)、`KingmechGatlingWeapon`・`BazookaRPG7Weapon`(空の骨組み)。
- 残っている TODO(わざと後回し):
  - `ReturnToOwner` の `OnStolenWeaponReturned()`、剣の `UpdateUsed` の `OnStolenWeaponHit()` はコメントアウト中(2-5で EnemyBase に足したら外す)。
  - 基底の `UpdateToHand` は空。`Detach → ToHand → Held` に進める処理もまだ(今は Detach のまま止まる)。
  - `m_modelHandle` は手順4・6・7で各武器のコンストラクタで入れる(剣は `Sword.mv1` を AsyncData に足してから)。
- **11/30 の時点で直しかけ**: `StolenWeapon.h` のデストラクタが `virtual ~StolenWeapon() = default;` のまま、`.cpp` にも `~StolenWeapon()` の中身があるので**二重定義でビルドが通らないはず**。`.h` を `virtual ~StolenWeapon();` にする。剣の `Draw` の else に `return;`(手に持つ形を書くまで原点に描かないように)もまだ。
- コミットはまだしていない(学校で続けるならコミット・プッシュが要る)。
- (追記・11/30 学校)二重定義は直してあった。**手順2-4・3-1〜3-3 まで書いた**(`Player::ReceiveStolenWeapon`(持っていたら前のを返す)/ `HasStolenWeapon`、Update・Draw、`PlayerStateWeaponUse`、切り上げの後の分岐、落下の除外)。2-5 は `CreateStolenWeapon` / `OnStolenWeaponHit` だけ(`OnStolenWeaponReturned` はまだ)。`StolenWeapon::GetOwner` を足した。トレーニングの「立っているだけ」はガードしないようにした(各敵の OnDamage)。剣兵の guardRate 40→20。家で Debug x64 のビルドが通るのを確かめた。
- **次**: ① `OnStolenWeaponReturned` を EnemyBase に足してコメントを外す ② 基底で `Detach → ToHand → Held` に進める(今は Detach のままなので `Use()` が何もしない) ③ 手順4(ガトリング)。4-3(600F 投げないとき・途中で抜けたとき、ボスは投げる/雑魚は返す)をどうするか決める。

### 2026-12-01 奪える武器(本番)基底の Detach → ToHand → Held まで
- `OnStolenWeaponReturned` は EnemyBase に入っていて、`ReturnToOwner` のコメントも外れている(前の「次」の①は済み)。
- 基底 `StolenWeapon` の動きを**ボスのガトリング(`KingmechGatling::UpdateCut`)と同じ形**にした(ユーザーが決めた):
  - `UpdateDetach`(ユーザー): `m_vel.y = kJumpSpeed`(25)から重力 `kGravity`(1.2)で跳ね上がる。`kDetachFrame`(20F)で `m_detachPos = m_pos` にして ToHand へ。
  - `UpdateToHand`: `m_detachPos` は跳ね上がりの続きで動き続け、描く位置 `m_pos` = `Lerp(m_detachPos, GetHandPos(), smoothstep)`。`kToHandFrame`(25F)で Held へ。
    Lerp の始まりに `m_pos` 自身を使わないのは、毎フレーム寄せが重なって速くなるため(`m_detachPos` = 何も引っ張らなかったときの位置)。
  - `GetHandPos`: プレイヤーの `hand_l` の位置(プレイヤーがいなければ今の `m_pos`)。Held の間は毎フレーム `m_pos = GetHandPos()`。
  - ToHand と Held を分けたままなのは、`Use()` を ToHand から受け付けるため。
  - 名前: `m_toHandStart` → `m_detachPos`。ノートの 4-3 も合わせて直した。
- Debug x64 のビルドは通った。**ゲームでの確認はまだ**。今は `m_pos` の最初の位置が無いので、武器はワールドの原点から跳ねる(4-4・6-3 の各武器のコンストラクタで入れると直る)。
- **次は手順4-4(`KingmechGatlingWeapon`)から**。最初はコンストラクタ: `AsyncData::KingmechGatlingModel` を `MV1DuplicateModel` して `m_modelHandle`、切れた瞬間の行列(`KingmechGatling` の `cutMat`)の4行目を `m_pos`、平行移動を0にした `cutMat` を `m_baseRot`、ボスの `spine_03` のフレームを探す。そのあと `UpdateHeld`(回す)・`OnUse`・`UpdateUsed`・`GetUseProfile`・`Draw`。
- コミットはまだ。

### 2026-12-01 奪える武器(本番)手順4 ボスのガトリングを新しい仕組みに移した(Claude が書いた)
- 時間が無いので手順4はClaudeが書き、ユーザーが読んで理解する形にした。
- `UseWeaponProfile::comboIndex`(-1なら animName)。`PlayerStateWeaponUse::Enter` は comboIndex があれば ComboChain の行の animName・blendFrame を使い、`ChangeAnimWithModelHandle(player->m_modelHandle, ...)` で流す(前の投げと同じ)。
- `StolenWeapon::ReturnToOwner` を virtual にした。
- `KingmechGatlingWeapon`: コンストラクタで `cutMat` から `m_pos` と `m_baseRot`、ボスの `spine_03`。Detach・ToHand は基底を呼んでから回す(0.25)、Held 0.5、Used 0.7。`UpdateUsed` はボスへまっすぐ飛び、225以内か90Fで爆発 → `OnStolenWeaponHit`。`GetUseProfile` は空中弱5(comboIndex)・0.3倍・17.2Fで投げ・22Fで落下・`BossPartThrowCamera`。**`ReturnToOwner` は返さずに投げる**(Detach なら Held にしてから `Use()`)。
- `KingmechGatling`(ボスの部品): Phase は Attached / Gone / Supply だけにした。`CalcArmMatrix`(腕の行列)・`Detach`(メッシュを消して Gone)を足し、Cut / Throw / UpdateCut / UpdateHold / UpdateThrown / Explode / GetHandPos / GetTargetPos とメンバーを消した。`DebugRemove` は `Detach` を呼ぶだけ。
- `BossEnemyKingmech`: `CreateStolenWeapon`(Attached でなければ nullptr、外す前に行列を取る、`m_stolenGatling` に覚える)、`OnStolenWeaponHit`(前の OnGatlingExploded)、`ThrowStolenGatling`(BossPartThrow の600Fの待ちから。武器があれば `ReturnToOwner`=投げる、無ければ立ち上がる)。`OnDamage` の切り上げは `CreateStolenWeapon` → ダメージ・血・BossPartThrow・`player->ReceiveStolenWeapon`。`CutGatling` / `OnGatlingExploded` / `ThrowPart` は消した。
- 4-7: `PlayerStateGuardBreakAttack::m_isToWeaponUse`(WeaponUse へ行く直前に true)。Exit で false なら `Player::ReturnStolenWeapon()`(足した)。
- 4-8: `PlayerStateBossPartThrow.h/.cpp`(vcxproj/filters・Player.h の include/friend)、`Player::RequestBossPartThrow` / `m_bossPartThrowTarget`、`EnemyBase::ThrowPart`、GuardBreakAttack のボスの投げの分岐を消した。
- 確認: Debug x64 のビルドは通った。一時コード(`GBSTEAL_AUTO=boss` でトレーニングに Kingmech を出す)で、切り上げで腕から切れる → 左手で回る → 投げる → 爆発で300ダメージ → 立ち上がる、を画面とログで確認した(一時コードは消した)。**600F 投げないとき・切り上げの途中で被弾したときはまだ試していない。実際に操作しての確認もまだ**。
- 気になる所(まだ直していない): 投げた後もボスに当たるまでは `HasStolenWeapon()` が true(Player は Finished になってから手放す)。その間に別の敵でガードブレイク→切り上げをすると、飛んでいる武器のまま WeaponUse に入る。
- **ユーザーが読んで理解したのは 4-4 まで**(12/01)。次は 4-5〜4-8 のコード(BossEnemyKingmech・KingmechGatling・BossPartThrow・PlayerStateGuardBreakAttack・Player)を読む。図解のページは https://claude.ai/artifact/BboKV5oE4ynNWR9U5gfCUP 。読み終わったら手順5(雑魚用のカメラを登録する)へ。

### 2026-12-01 空中で m_isDieOut になった敵が着地で死ななかった件
- 原因: `m_isDieOut` を見て `EnemyDie` に移るのは `EnemyHitDrop` の着地だけだった。打ち上げ(HitAir → AirStay → AirFall)や空中の横の攻撃(HitGround → AirStay → AirFall)で HP0 になると、着地で `NextAfterRecover`(Idle)に戻り、HP1・被弾しない敵として残っていた。
- `EnemyAirFall` / `EnemyHitGround` / `EnemyHitLargeHit` の着地(床にいるとき `NextAfterRecover` へ行く所)で、`m_isDieOut` なら `m_isDead = true` → `EnemyDie`(HitDrop と同じ)。
- `EnemyBase::OnDamage` の早期 return から `m_isDieOut` を外した(空中コンボを続けられるように)。叩きつけ・キリモミはやられ判定を切るので、それ以降は当たらない。ボス(R0 / R1 / Kingmech)の OnDamage の同じ return はそのまま。
- Debug x64 のビルドは通った。**ゲームでの確認はまだ**。
### 2026-12-01 奪ったバズーカ(ミサイル)が白くなる件
- 原因(見込み): `GuardBreakSteal::Draw` を `DrawEffekseer3D` の後に `MV1DrawModel` で描いていたので、ミサイル・爆発のエフェクトが出ている間は Effekseer の描画の状態が残り、テクスチャが白くなることがあった。
- `SceneMain::NormalDraw` でプレイヤーの直後(エフェクトより前)に描くようにし、描き方を敵が持っているときと同じ `ModelShaderManager::DrawModel` にした。
- Debug・Release(x64)のビルドは通った。**ゲームでの確認はまだ**。

### 2026-12-01 奪える武器(本番)手順5 雑魚用のカメラを登録した(Claude が書いた)
- `CameraStateName::GuardBreakCamera` を足した(最初は StolenWeaponCamera にしたが、ユーザーの希望で改名)(`BossPartThrowCamera` の下)。`ChangeStateFromScene` で `GuardBreakCamera`(肩越しに見下ろす C3)を作る。試作の `GuardBreakStealCamera` をクラス名・ファイル名・`Type`(33)とも `GuardBreakCamera` に改名し、`[GBSteal] 試作` の印を外した(**手順8で試作と一緒に消さない**)。
- `CameraManager.cpp`: Type→名前の switch に `GuardBreakCamera`、`IsFovOffsetCamera` に足した(ボス戦の視野角 +20° が消えないように。`BossPartThrowCamera` と同じ扱い)。
- 敵の位置は**プレイヤーの武器から取る**(案1): `Player::GetStolenWeapon()` を足し、`GuardBreakCamera::UpdateEnemyPos` で `GetStolenWeapon()->GetOwner()`。`Battle/GuardBreakSteal.h` の include は消した。
  - 見失ったら最後の位置のまま(ノートは「いなければ false」だったが、カメラが急に回るので変えた)。最初から武器が無ければプレイヤーの向きで見る。
  - **試作(`PlayerStateGuardBreakSteal`)は武器を Player に持たせていないので、このカメラは敵を見なくなった**(プレイヤーの向きで見る)。試作は手順8で消す。
- Debug・Release x64 のビルドは通った。**まだどの武器の `GetUseProfile` からも使っていない**(剣兵 手順6 で `camera = GuardBreakCamera` にする)。ゲームでの確認はまだ。
- 次は手順6(剣兵)。ユーザーは手順5のコードを読む。

### 2026-12-01 奪える武器(本番)手順6 剣兵(Claude が書いた)
- 剣のモデル: `AsyncData::EnemySwordModel`(`data/Enemy/Part/Swordman/Sword.mv1`)。`System::LoadEnemy` の Swordman で読む(ステージのモデルなので `ReleaseStage` で消える。Terminate にも足した)。
- 基底 `StolenWeapon` に `AxisMatrix`(試作の `GuardBreakSteal::AxisMatrix` を三項演算子なしで)・`SafeNorm`・`GetPlayerFramePos` を足した。**ノートは剣のクラスに置く形だったが、手順7の RPG7 でも使うので先に基底へ移した**。
- `SwordmanSwordWeapon`: コンストラクタに `detachMat`(外れた瞬間の `mixamorig:Sword_joint` の行列)。Detach / ToHand はその向きのまま、Held は左手(前腕の向き＋上へ0.6)、Used は今までの投げ。描き方は `ModelShaderManager::DrawModel`(血殺中は黒)。
  `GetUseProfile`: 空中弱攻撃5(`comboIndex`)、速さ0.5、使う17.2F、終わり22F、カメラ `GuardBreakCamera`。刺さったら `owner->OnStolenWeaponHit()`(コメントを外した)。
- `EnemySwordman`: `CreateStolenWeapon`(剣の骨の行列を取る → 剣を隠す(`Paladin_J_Nordstrom.001`)→ `EnemyWeaponStolen` へ)、`OnStolenWeaponHit`(血殺 40F・スロー0.3を30F・カメラはそのまま → HP0。地上なら `EnemyDie`、空中なら `m_isDieOut` で `EnemyHitDrop`(下へ14)、やられ判定を切る)、`OnStolenWeaponReturned`(剣を出す → `NextAfterRecover`)。
- `Character/Enemy/State/Hit/EnemyWeaponStolen`(新規、vcxproj/filters・EnemyBase.h の include/friend): `KnockDownLoop` をループ(0.5倍)、その場で止まる、300F で `NextAfterRecover`(保険)。
- 入口: `EnemyBase::OnDamage` の最初のほう(`[GBSteal]` の前)で、`GuardBreakAttack1` が当たり `CreateStolenWeapon()` が武器を返したら、ダメージ(HP1は残す)・血しぶき → `player->ReceiveStolenWeapon` → return。**剣兵はここで return するので試作(`GuardBreakSteal::OnUpperHit`)には行かない**。バズーカ兵はまだ試作のまま。
- Debug・Release x64 のビルドは通った。**ゲームでの確認はまだ**(トレーニングで剣兵を割る → 左手に剣 → 投げて刺さって血殺、剣兵のステートが EnemyWeaponStolen、Held の剣の向き、外れた瞬間の剣の位置)。
- 次は手順7(バズーカ兵)。ユーザーは手順6のコードを読む。

### 2026-12-02 奪える武器(本番)手順7 バズーカ兵(Claude が書いた)
- 弾は `EnemyBazookaMissile` を使い回す。コンストラクタの最後に `Collider::Faction faction`(省略で Enemy)。Player のときは: 地面の予告の円を出さない、飛んでいる判定・爆発の判定の陣営が Player、爆発の `AttackData::isStolenWeapon = true`(足した)。敵の弾の動きは今まで通り。
- `EnemyBazookaMissileCol::OnCollision`: 自分の陣営が Player なら、敵・ボスのやられ判定(Hit)に触れたら爆発。
- `EnemyBase::OnDamage`: 切り上げの奪う処理のすぐ後で、`data.isStolenWeapon` なら `OnStolenWeaponHit()` → return。
- **`EnemyBase::OnStolenWeaponHit` の標準を「雑魚なら `DieByStolenWeapon()`、ボスは何もしない」にした**(ノートは各敵の override。剣兵と同じ中身になったのでまとめた)。`DieByStolenWeapon`(protected): 血殺(40F・スロー0.3を30F・カメラそのまま。もう血殺中なら出し直さない)→ HP0・やられ判定を切る → 地上は `EnemyDie`、空中は `m_isDieOut` で `EnemyHitDrop`(下へ14)。2回目からは何もしない(RPG7 は何発も当たる)。定数は EnemyBase.cpp 先頭の `kStolen〜`。**剣兵の `OnStolenWeaponHit` の override と定数は消した**(同じ動き)。ガンナーなど奪えない雑魚も、爆発に巻き込まれたら即死する。
- `BazookaRPG7Weapon`: コンストラクタに `detachMat`(敵の RPG7 の今の行列。`EnemyBazookaWeapon::GetMatrix` を足した)。Detach / ToHand は外れた向きのまま、Held は左肩に担ぐ(試作の形)。`OnUse` で発射口(`VGet(0,9,70)`)から奪った敵の胸へ5発(少しずつずらす)。まわりの敵は爆発の範囲(190)・飛んでいる判定に触れたら巻き込まれる(試作の PickTargets のような狙い分けはしていない)。`UpdateUsed` で弾を回し、全部終わって40F たったら Finished。撃ってから40F(アニメの終わり)は肩に担いだまま描く。
- `GetUseProfile`: `animName = "AirBazookaFire"`(アニメCSVの key)、0.6倍、4Fから、14Fで撃つ、38Fで落下、ブレンド6、カメラ `GuardBreakCamera`。`UseWeaponProfile` に `blendFrame` を足し、`PlayerStateWeaponUse` は comboIndex が -1 なら `player->GetAnimName(animName)` で流す。
- `EnemyBazooka`: `m_isWeaponStolen`(Draw で RPG7 を描かない)、`CreateStolenWeapon`(行列を取る → 隠す → `EnemyWeaponStolen`)、`OnStolenWeaponReturned`(出す → `NextAfterRecover`)。**バズーカ兵も EnemyBase::OnDamage で return するので、試作(`GuardBreakSteal::OnUpperHit`)には行かなくなった**。
- 確認: Debug x64 のビルドは通った。`GBSTEAL_AUTO=baz` の自動テストで、切り上げで RPG7 が外れる → 左肩に担ぐ → 撃つ → 血殺 → バズーカ兵が `EnemyDie` を画面とログで確認した。**まわりの剣兵が巻き込まれたか、切り上げの途中で被弾したとき・実際の操作はまだ見ていない**。
- 次は手順8(試作を消す)。

### 2026-12-02 剣のガードブレイクの血殺でカメラが上に傾く件
- 原因: 新しい `PlayerStateWeaponUse` はアニメの `endFrame`(剣は22F)で落下に移る。剣は約9Fで刺さるので、血殺が始まって実フレームで約2F後にステートが終わり、カメラが `PlayerFollowCamera` に戻っていた。`PlayerFollowCamera::Enter` は縦の角度を π/10 に戻すので、見下ろしていたカメラが血殺の最中に起き上がって見えた(試作 `PlayerStateGuardBreakSteal` は血殺から実フレーム45Fは待っていた)。
- `UseWeaponProfile::afterKillFrame`(-1 なら今まで通り endFrame で落ちる)。0以上なら、使った後に血殺(`GetIsUltimating`)が始まってから実フレームでその数だけ待って落ちる。血殺が始まる前は、endFrame を過ぎても武器が飛んでいる間は待つ。当たらなかったときは入ってから実フレーム150F(`kTimeout`)で落ちる。
- 剣だけ 45(試作と同じ)。RPG7・ガトリングは -1 のまま。
- Debug(x64)でビルドは通った。**ゲームでの確認はまだ**。
- (追記)**バズーカでまわりの敵も狙うようにした**(ユーザーの案)。
  - `StolenWeapon` に `std::weak_ptr<EnemyManager> m_enemyManager` と `Init(enemyManager)`。武器を作るのは敵で、敵は EnemyManager を持っていないので、**`Player::ReceiveStolenWeapon` で `Init(m_enemyManager)` を呼ぶ**(コンストラクタでは渡さない)。
  - `BazookaRPG7Weapon::PickTargets`: [0]=奪った敵、その後に奪った敵から1500以内の敵を近い順に3体まで(死んでいる・処刑中・ボスは除く)。1体に1発ずつ撃ち、5発に足りない分は奪った敵へ(狙うのは最大4体なのでいつも5発)。値は .cpp 先頭の `kNeighborRange` / `kNeighborNum` / `kMissileNum`(最低の数)。
  - 自動テスト(`GBSTEAL_AUTO=baz`、バズーカ兵の左右に剣兵2体)で、3体とも倒れるのを画面で確認した。剣は1体だけのまま(巻き込みは後で決める。案は刺さった所で衝撃波)。

### 2026-12-02 奪った武器を手に取るまで回す(UpdateSpin)
- `StolenWeapon` に `UpdateSpin(速さ)`(`m_spinAngle` を 速さ×タイムスケール 進める)と `CalcSpinMatrix(向き, 軸, 中心)`(中心で回す → 向き → `m_pos`。軸・中心はモデルの空間)。Kingmech の `AddSpin` / `m_spinAngle` はこれに置き換えた(動きは同じ)。
- 剣・RPG7 も `UpdateDetach` / `UpdateToHand` で回す(前は外れた瞬間の向きのまま動いていた)。軸はどちらもモデルの X(縦に回る)。剣は 0.4/F・中心 `kSwordCenter`、RPG7 は 0.3/F・中心 `kRPG7Center`(RPG7.x の頂点の範囲の真ん中 0,1.1,-13.6)。
- 手に取った瞬間(Held)は今まで通り持つ形へ一気に切り替わる。
- Debug x64 のビルドは通った(出力は scratchpad)。**ゲームでの確認はまだ**(回る向き・速さ、手に取る瞬間の切り替わり)。

### 2026-12-02 ガードブレイクを溜め攻撃・スキルで割るようにした(A案)
- 強攻撃ではもう割れない(弱攻撃と同じくゲージ → 満タンで弾く)。割れるのは: 溜め攻撃の2発目(`AttackType::ChargeAttack` = 8、`ComboChain01.csv` のチャージ攻撃2の attackType を 8 に)・スキル強の Skill0(`comboIndex == SkillAttack0`)・スキル弱の各段の最後の一撃(`SkillLightAttack && isLastHit`。1段目なら22F)。
- `EnemyGuard::OnGuardHit` が `GuardHitResult`(Blocked = ここで終わる / DamageOnly = ダメージだけでガードのまま / Damage = 今まで通り)を返す。スキル弱の途中の当たりは DamageOnly(BlockHit のアニメ、確定ヒットは入れない)、スキル強(Skill0 以外)・必殺技は Damage。
- OnDamage(EnemyBase・海賊R0・R1・Kingmech): ガード中は必ず OnGuardHit を呼び、Blocked なら return、DamageOnly なら HP・血・死ぬ処理まで通してステートの切り替えの前で return。
- `Player::UpdateGuardBreakChance`: 溜め攻撃・スキル攻撃のステート中でもチャンスに入る(スキルは途中で止まる)。
- (変更)溜め攻撃は**1発目で割る**: `ComboChain01.csv` のチャージ攻撃1・2とも attackType 8。1発目が強攻撃(攻撃力100)のままだと parryGauge 100 に1回で届いて弾かれていた。
- 割った一撃にはダメージが入らない。ガード中の敵にはスキル弱の1段目(22F)でほぼ割れる。ガードの時間切れ(guardTime)は DamageOnly でも戻していない。
- Debug x64 のビルドは通った。**ゲームでの確認はまだ**。

### 2026-12-02 奪える武器(本番)手順8 試作を消した(Claude が書いた)
- 消したファイル: `Battle/GuardBreakSteal.h/.cpp`、`Character/Player/State/Attack/PlayerStateGuardBreakSteal.h/.cpp`(vcxproj/filters からも)。`Camera/CameraState/GuardBreakCamera` は本番で使うので残した。
- 消した差し込み: `EnemyBase.cpp` の include と `OnUpperHit`、`EnemyBase.h` の `m_gbStealWeaponHidden`・friend、`PlayerStateGuardBreakAttack.cpp` の include と「試作の武器を奪っていたら PlayerStateGuardBreakSteal へ」の if、`Player.h` の friend 2つ、`Player.cpp` の include と落下の除外の `PlayerStateGuardBreakSteal`、`SceneMain.cpp`(include・Init・Update・Draw・デストラクタ)、`EnemyBazooka::Draw` の `m_gbStealWeaponHidden`、`Application.cpp` の `-gbsteal`。
- `ComboChain01.csv` のガードブレイクアタック0 のノックバックY 0 は仕様なので残した。
- **自動テスト(`GBSTEAL_AUTO` / `GBSTEAL_SHOT` / `-gbsteal`)も一緒に無くなった**。欲しければ別のデバッグ機能として作り直す。
- `[GBSteal]` の検索は0件。Debug・Release(x64)のビルドは通った。**手順4〜7の確かめ(ゲームでの操作)はまだ**。

### 2026-12-02 チュートリアルの動画のページ(TutorialScene)
- `Tutorial.csv` の type が `Movie` の行は動画として流す。`Page::isMovie`、`ChangePage(next)`(前のページの動画を `PauseMovieToGraph`、新しいページが動画なら `SeekMovieToGraph(0)` → `PlayMovieToGraph(DX_PLAYTYPE_LOOP)`)。最初のページはコンストラクタの最後で `ChangePage(0)`。読み込みは画像と同じ `LoadGraph`、描画は `DrawExtendGraph`、解放は `DeleteGraph` のまま。
- テスト用の4秒の動画 `data/Tutorial/test_movie.mp4` / `test_movie.ogv`(ffmpeg の testsrc2、640x360・音なし)。`Move` の2ページ目を `test_movie.mp4` にしてある(本番の動画ができたら差し替える)。
- 確認: Debug・Release のビルドは通った。一時コードで Move の2ページ目を開いて撮り、mp4 が流れて4秒で頭に戻ることを確認した(このPC)。ogv・ページを行き来したときの頭出し・ほかのPCでの mp4 は未確認。mp4 が映らないPCがあれば ogv にする。

### 2026-12-02 チュートリアルの攻撃の動画(切り抜き)
- ユーザーの録画 `Videos/画面録画/画面録画 2026-12-02 214816.mp4`(1282x752・30fps。ウィンドウの枠込みで、ゲームは `crop=1280:720:1:31`)から4本を切り抜いた。640x360・H.264・音なし(`ffmpeg -ss 開始 -to 終わり -an -vf "crop=1280:720:1:31,scale=640:360:flags=lanczos,format=yuv420p" -c:v libx264 -crf 20`)。
  - `attack_weak.mp4` 1.5〜4.5秒(弱4段) / `attack_heavy.mp4` 9.85〜12.0秒(強3段) / `attack_charge.mp4` 32.2〜35.2秒(ため→2段の斬撃) / `attack_rise.mp4` 18.4〜20.85秒(12/03 に差し替え。X×3→Y の回転斬り上げ(切り上げ攻撃3・index 28、判定4回)。最初は 12.6〜14.4秒の X→Y の切り上げ(7)だった)。
  - 押した時刻は左下のボタン表示の光り方で割り出した(X の板は白く・Y の板は赤く光る)。
- `Tutorial.csv` の `Attack` を画像1枚 → この動画4ページにした(`attack_0.png` は使わなくなった)。→ 同じ日に2ページに変えた(下の欄)
- (同じ日に Attack を最初のチュートリアルにした。下の欄)

### 2026-12-02 チュートリアルの1ページに画像・動画を2つ出す
- `Tutorial.csv` の type・file を `;` で2つまで並べられる(例 `Movie;Movie,attack_weak.mp4;attack_heavy.mp4`)。3つ目からは読まない。type が足りなければ1つ目と同じ。
  - `TutorialPageData::types / files`(vector)。`DataManager::LoadTutorial` で `Split(';')`(`kTutorialMediaMax` 2)。
  - `TutorialScene::Page::media`(`Media` = handle・isMovie)。`ChangePage` は全部の動画を止める・頭から流す。`DrawMedia`: 1つなら今まで通り 640x360、2つなら 540x304 を間40で画面の真ん中に横並び(`kPairImage〜`)。見出し・説明・ページ数は今まで通り x=320(左へ寄せると後ろのHUDと重なった)。
- `Attack` は2ページ: 1枚目 弱攻撃＋強攻撃の動画2つ、2枚目 ため攻撃。(12/03 に3・4枚目に切り上げ・空中攻撃を足したが、フェーズ2の `AirAttack` へ移した。下の 12/03 の欄)
- **最初のチュートリアルを Attack にした**(`PhaseStage004.csv`(列車ステージ)の Start の eventParam を Move → Attack)。Move はどこからも出ない。
- 確認: Debug・Release のビルドは通った。一時コードで列車ステージ(`-bench -stage=2`)で開いて撮り、2つ並びで両方流れること、ページを行き来して頭から流れ直すことを確認した(一時コードは消した)。実際に操作しての確認はまだ。

### 2026-12-03 切り上げ・空中攻撃のチュートリアル(フェーズ2で出す)・列車ステージで撮り直した
- `Tutorial.csv` に `AirAttack`: 1枚目 切り上げ攻撃(`attack_rise.mp4`)、2枚目 空中攻撃の弱＋強の2つ(`attack_air_weak.mp4`・`attack_air_heavy.mp4`)。`Attack` の3・4枚目から移した。
- `PhaseStage004.csv`(列車ステージ)の `1,AllDead,A,2` の event を `Tutorial,AirAttack,60`(フェーズ2が始まって60F後に開く)。
- 3本とも列車ステージで撮り直した(ユーザーの録画は使っていない)。一時コードで `-bench -stage=2` の中を自動で操作し(`Input::StartRecord` に毎フレーム1フレーム分のボタンを入れる)、毎フレーム JPEG に保存 → ffmpeg で 640x360・30fps・音なし。一時コードは消した。
  - 切り上げ: X→X→X→Y で回転斬り上げ(index 0→1→2→28)、2.7秒。弱3の Y は入力の受付(comboInputStart 20)より前に押すと効かない。
  - 空中弱: 回転斬り上げの後、落ちながら X を連打 → 空中弱1〜5(8→12)、3.0秒。**空中の X は近くに空中の敵がいないと空中弱5(叩き落とし)になる**ので、打ち上げた敵がいるときに撮る。回転斬り上げ(28)の最中の X は次へつながらなかった(押したのは落ち始めてから)。
  - 空中強: ジャンプ→Y で地面へ突き下ろす(13)、1.6秒。着地の衝撃で剣兵2体が倒れる。
- 確認: 一時コードでフェーズ1の敵を消して、フェーズ2の始まりで `AirAttack` の1ページ目が開くのを撮った。Debug・Release のビルドは通った。実際に遊んでの確認はまだ。

### 2026-12-03 残りのチュートリアルの動画を撮った(どこに出すかの割り振り・動画だけ)
- 割り振り(ユーザーが決めた): **列車ステージ(004)** 開始→1 攻撃 / 1→2 切り上げ・空中攻撃(ここまで入っている) / 2→3 部位破壊→確殺 / 3→4 スキル攻撃(弱・強)・敵のガード・ガードブレイク / 4→5 必殺技→血殺・真血殺・HUD の見方 / 5→6 ロックオンと対象の切り替え。
  **チュートリアルステージ(006)** スタート 次の目的地を見る(RT)・チェックポイント / 最初の縦穴の前 ジャンプ・壁キック / 壁走りの前 壁走り / 倉庫 暗殺 / 最後の戦闘は空けておく。まだ置いていない: 回避・ジャスト回避、回復。
- 動画は**出すステージで撮った**(一時コードで `-bench` の中を自動で操作して毎フレーム JPEG → ffmpeg で 640x360・30fps・音なし。一時コードは消した)。`data/Tutorial/` に置いた。
  - 列車: `partbreak.mp4`(部位破壊 1.6秒)・`partbreak_kill.mp4`(確殺 2.6秒)・`skill_weak.mp4`(2.6秒)・`skill_heavy.mp4`(3.0秒)・`guard.mp4`(敵がガードする 2.2秒)・`guardbreak.mp4`(ため→ブレイク→Y→武器を奪って血殺 3.6秒)・`ult.mp4`(LT→スキルで血殺 3.6秒)・`ult_finish.mp4`(LT 2回で真血殺 5.4秒)・`lockon.mp4`(R3→右スティックで切り替え→戻す 4.2秒)。HUD は画像 `hud_gauge.png`(左上を切り抜き)・`hud_button.png`(左下を2倍)。フェーズ4の屋根の上は暗め。
  - チュートリアルステージ: `wallkick.mp4`(最初の縦穴を壁キックで登る 2.6秒)・`wallrun.mp4`(Run_Dock の壁を走って向こうの足場へ 2.5秒)・`assassin.mp4`(倉庫の見張りの背後から暗殺 2.6秒)。
- **まだ**: `Tutorial.csv` の行と、`PhaseStage004.csv` の 2→3・3→4・4→5・5→6 の event、チュートリアルステージ(006)の出す場所(敵を倒す前に出すなら EnterArea のフェーズが要る)。説明文も未作成。
- チュートリアルステージにはチェックポイントが無かったので、RT の「次の目的地を見る」とチェックポイントの動画は撮れていない。→ 同じ日にチェックポイントを置いた(下の欄)。動画はまだ。
- 撮るときに分かったこと: 見張り(Watch)の敵に Y を押すと暗殺になる(撮影では `SetIsPlayerFound(true)`)。ロックオンの切り替えは敵から約420まで近づかないと効かなかった。チュートリアルステージは登場演出の約330F は入力を受けない。

### 2026-12-03 チュートリアル画面のデザイン(TutorialUI、T2 中央の一枚)
- 案は `../tools/TutorialMock/tutorial_mock.html` の4つで、**T2(後ろのゲームを赤黒に透かし、真ん中の枠に動画と説明)に決定**。ポーズ・ステージセレクトと同じ MenuUI の素材を使う。
- `UI/Menu/TutorialUI.h/.cpp`(MenuUI 継承、vcxproj/filters に登録)。`TutorialScene` が `unique_ptr` で持ち、描画は全部ここ。前の DrawContent / DrawMedia(白い文字だけ)は消した。
  - 後ろ: 毎フレーム `GetDrawScreenGraph` で今の画面を写し、`GraphFilter(MONO)` → 赤を掛けて重ね、黒を 115 重ねる。そのうえに格子・ドットの雨・周辺減光。
  - 枠: 150,52〜1130,648。見出しの帯に「チュートリアル」と右に「1 / 2」。動画は 16:9 で1つか2つ(2つなら下に見出し)、四隅に鉤。ページ名・線・説明は真ん中ぞろえ。送れる向きに矢印、下にページの菱形、下のボタン説明(最後のページは「A 閉じる / ← 前へ」)。値は .cpp 先頭。
  - 説明文の `X` `Y` `A` `B` `RB` `LB` `RT` `LT` は `data/UI/button/` の画像にして描く(Shift-JIS の2バイト目に英字が来るので、2バイト文字を先に分けてから探す)。画像は読むときに透明な余白を切っている(X・Y は余白が大きい)。句読点は行の頭にしない。
  - 演出: 開く(後ろ6F・枠は2F遅れで左から10F、ちらつき)、ページを替えると送った向きから8Fで入る、閉じる(10Fで右へ抜けて消え、14Fで `PopScene`)。開いてから10Fは入力を受けない。
- `Tutorial.csv` に7列目 `caption`(動画ごとの見出し、`;` 区切り・省略可)。`TutorialPageData::captions`、`DataManager::LoadTutorial` で読む。Attack 0 と AirAttack 1 に入れた。
- 確認: Debug(x64)はビルドが通った。一時コードでステージに入ってすぐ Attack / AirAttack を開き、Release(scratchpad に出したもの)で画面を撮った(一時コードは消した)。**Release(x64)は exe が起動中で上書きできなかった**。**ページ送り・閉じる演出・最後のページの表示は操作して見ていない**。

### 2026-12-03 チュートリアルステージ(006)にチェックポイントを置いた
- `data/Stage/Checkpoints/Stage006.csv`(4か所。列は Stage005 と同じ、半径は全部150):
  - `CP_Start`(0,0,0、向き0、phase1): スタート。始まったときに中にいるので演出なしで起動済み。
  - `CP_Warehouse`(3150,500,3200、向き0、phase1): 荷揚げ場から倉庫の見張りへ向かう幅3mの通路の入口(天井 y1050。柱は天井を抜ける)。スタートから見て最初の「次の目的地」。
  - `CP_Neon`(2300,500,4550、向き-90、phase2): 倉庫の裏口(扉 x2630)を出た街。連続壁走り・空中暗殺の前。
  - `CP_Courtyard`(-1350,100,4550、向き-90、phase3): 中庭(Area_Battle と同じ所)。3体の戦闘の前。
  - 最後の縦穴の前には置いていない(移動だけのフェーズには置かない決まり)。最後の戦闘の後は「次」が無い。
- 床の高さは `../tools/GateModel/probe_gap.exe` で当たり判定から測った(通路の入口は上から探すと y1100 の物に当たるので、y800 から探した)。
- 確認: 一時コードで各チェックポイントの手前に置いて撮り、順番に踏ませた(一時コードは消した)。倉庫の通路の奥・裏口の前に柱と CHECKPOINT の文字が見え、踏むと last が 0→1→2→3 と進み、中庭で起動の演出が出た。**実際に歩いて踏む・死んで戻る・RT で見る確認はまだ**。Debug はビルドした。Release は exe が起動中でリンクできなかった。

### 2026-12-03 チュートリアルステージ(006)に壁キック・壁走り・暗殺のチュートリアルを出すフェーズを足した(案1)
- 場所に着いたら開くように、**エリアに入ったら進むフェーズを3つ前に足した**。遷移表 `PhaseStage006.csv`:
  `0 Start→1` / `1 EnterArea Area_Kick→2 / Tutorial,WallKick,10` / `2 EnterArea Area_Run→3 / Tutorial,WallRun,10` / `3 EnterArea Area_Assassin→4 / Tutorial,Assassin,10` / `4 AllDead T1→5` / `5 AllDead T2→6` / `6 AllDead T3→7` / `7 EnterArea Area_Goal→-1 GameClear`。
- 番号を付け直した物(前の番号 → 今):
  - `Enemies/Enemies006.csv`: 見張り T1 1→4(Area_Assassin に入ったときに出る。部屋の中なので見えない所で出る)、空中暗殺の T2 2→5、中庭の3体 T3 3→6。
  - `Gates/Stage006.csv`: 倉庫の裏口のシャッター openPhase 2→5、塔の縦穴のシャッター 4→7。
  - `Checkpoints/Stage006.csv`: CP_Warehouse 1→4、CP_Neon 2→5、CP_Courtyard 3→6(CP_Start は1のまま)。
- エリアを2つ足した(`PhaseAreas/Stage006.csv`。床の高さは probe_gap で測った): `Area_Kick`(0,150,650 / 700,150,100。操車場の、最初の縦穴の5mほど手前の幅いっぱい)、`Area_Run`(500,650,2000 / 100,150,500。荷揚げ場の、壁走りの足場の縁の約7m手前を横切る帯)。暗殺は前からある `Area_Assassin`(倉庫の通路)を使う。
- `Tutorial.csv` に `WallKick` / `WallRun` / `Assassin`(1ページずつ、動画は wallkick / wallrun / assassin.mp4)。説明文は仮。
- **Unity から書き出し直すと消える**: `Enemies006.csv` のフェーズ番号・`PhaseAreas/Stage006.csv` の Area_Kick / Area_Run(TutorialStageTool)、`Gates/Stage006.csv` の openPhase(GateAssetTool.ExportTutorialGates)。Unity 側も同じに直すこと(Unity MCP がつながらなかったので直していない)。
- 確認: 一時コードで各エリアにプレイヤーを置き、敵は DebugClearEnemies で消して通した(一時コードは消した)。フェーズが 1→2→…→7 と進み、3つのチュートリアルが開いて動画と説明が出た。フェーズ4で見張りが部屋に出て、フェーズ5で裏口のシャッターが開いた。**実際に歩いて通す・死んでチェックポイントから戻る確認はまだ**。Debug・Release ともビルドした。
- このときチュートリアルの画面(`TutorialScene` → `UI/Menu/TutorialUI`)は別の作業で作り直し中だった(撮った画面はその新しい見た目)。

### 2026-12-04 列車ステージ(004)の残りのチュートリアルを登録した
- `Tutorial.csv` に4つ(9ページ)を足した。説明の文は仮。
  - `PartBreak`: 部位破壊(`partbreak.mp4`) → 確殺(`partbreak_kill.mp4`)
  - `Skill`: スキル(`skill_weak.mp4`・`skill_heavy.mp4` を並べる) → 敵のガード(`guard.mp4`) → ガードブレイク(`guardbreak.mp4`)
  - `Ult`: 必殺技(`ult.mp4`) → 真血殺(`ult_finish.mp4`) → 画面の見かた(`hud_gauge.png`・`hud_button.png` を並べる)
  - `LockOn`: ロックオン(`lockon.mp4`)
- `PhaseStage004.csv`: 2→3 `PartBreak`、3→4 `Skill`、4→5 `Ult`、5→6 `LockOn`(どれも 60F 後。前の 0→1・1→2 と同じ)。これで 12/03 の割り振りの列車の分は全部入った。
- 確認: 一時コード(`-cpcheck`、消した)で列車ステージの敵をフェーズごとに消して 1→6 まで進め、6つのチュートリアル・13ページが順に開くのを撮った。新しい9ページは説明が2行に収まり、動画・画像も出た。Debug・Release ともビルドした。**実際に遊んで出るタイミングの確認はまだ**。
- 気になる所: ロックオンの「R3」は文字のまま(ボタンの画像が無い)。部位破壊の「部位を失った敵は弱ります」は中身を確かめていない。

### 2026-12-04 「次の目的地を見る」と HUD のチュートリアルを動画にした
- `data/Tutorial/looknext.mp4`(3.0秒): チュートリアルステージ(006)のスタートで、登場の演出が終わってから RT を押し続ける(色が抜けて次のチェックポイントの紋が出る)。**ボタンは RT**(ユーザーは LT と言っていたが、コードは `IsPressed("RT")`)。
  - スタートが原点なので、撮るときはデバッグの座標軸(`SceneMain::DrawGrid` の緑の線)を一時的に消した。
- `data/Tutorial/hud_gauge.mp4`(6.6秒・左上を切り抜き)・`hud_button.mp4`(3.0秒・左下を拡大): 列車ステージのフェーズ4で、攻撃でゲージがたまる → LB＋X でスキル(25 使う) → 被弾で HP が減る → 必殺技ゲージが満タンで光る。切り抜く範囲は前の画像と同じ。
- `Tutorial.csv`: `Ult` の3ページ目(画面の見かた)を画像2枚 → 動画2本にした。`LookNext`(次の目的地)を足した。前の `hud_gauge.png`・`hud_button.png` は使わなくなった(消していない)。
- `PhaseStage006.csv`: 0→1 に `Tutorial,LookNext,30`。登場の演出の間は「イベント中」でチュートリアルを開かないので、演出が終わってから開く。
- 確認: 一時コード(消した)で、006 のスタートで「次の目的地」が開くこと、列車で必殺技の3ページ目に動画2本が並んで流れることを撮った。Debug・Release ともビルドした。

### 2026-12-04 チュートリアルステージの最初のチュートリアルが閉じなかった件
- 原因: `SceneMain::NormalUpdate` の最初で `SetInputBlocked(GetIsEventPlaying())`(登場演出中なので true)→ 同じフレームの中で演出が終わる → 最後に `CanOpenTutorial()` が通って `TutorialScene` が開く。チュートリアルの間は SceneMain が更新されないので、入力止めが true のまま残り、A・B が効かなかった。
- 直した(案2): チュートリアルを開く `if` の中、`PushScene` の直前で `Input::GetInstance().SetInputBlocked(false)`。
- 確認: 一時コードで、チュートリアルが開いている間の入力止めが 直す前 1 → 直した後 0 になったのを記録した。実際にパッドで閉じる確認はまだ。Debug・Release ともビルドした。

### 2026-12-04 LT・RT のボタン画像を赤黒にした・起動の引数 -tutorial
- `data/UI/button/LT.png`・`RT.png` を LB・A・B と同じ赤黒にした(作り方は `../tools/ButtonIconGen/MakeTriggerLTRT.ps1`)。
- 起動の引数 `-tutorial=Ult`(Tutorial.csv の id)でチュートリアルだけを開ける(`Application::Run`。前のシーンが無いので `Input::Init` もここで呼ぶ)。
- 確認: Debug で `-tutorial=Ult`・`-tutorial=LookNext` を開いて撮り、説明文の中の LT・RT がほかのボタンと同じ大きさで読めることを見た。黒い縁は暗い背景だと見えない(A・B も同じ)。
- 列車ステージの終わりの演出(`EndingUI::DrawSkip`)の Y を、輪の内側にぴったり入る大きさにした。Y.png は 64px のうち丸が 26px で周りが余白なので、その割合(`kButtonYContentRate`)で割って描く大きさを出す。`-bench=3000 -stage=2 -ending` で撮って確認した。
- 「長押しでスキップ」が右端で切れていたので、文字の右端を `kSkipRightX`(1240)に合わせ、Y の位置は文字の幅から決めるようにした。
- (12/04)大きくした Y ががびがびだった(32px のドット絵の Y.png を約1.5倍にニアレストで描いていた)。`data/UI/button/Y_hd.png`(128px、A.png を上下反転して字を Arial Bold の Y に描き替え)と、
  それを描く大きさ(丸38px)にきれいに縮めた `Y_skip.png`(50px)を作り、`EndingUI` は `Y_skip.png` をほぼ等倍・バイリニアで描く(`kButtonYContentRate` = 97/128)。作り直しは `../tools/ButtonIconGen/MakeButtonY.ps1`。
  ほかの所(暗殺・確殺UIなど)の `Y.png` はそのまま。Debug・Release をビルドし、`-bench -stage=2 -ending` で撮ってなめらかなのを確認した。

### 2026-12-04 ステージセレクトの詳細を「画像を敷いて文字を重ねる」形にした(モックの C 案)
- 案は `../tools/StageSelectMock/stage_select_mock.html` の C。右のパネルを 460,117〜1210,623(左の一覧と同じ高さ)に広げ、ステージの画像を全面に敷いて、下・左・上を暗くし、名前(32px)・説明・備考を重ねる。
- `MenuUI` に画像モード(`SetDetailImageMode(true)`)を足した。**使うのはステージセレクトだけ**(ポーズ・トレーニング・チュートリアルなどの MenuUI は今まで通り)。
  - `SetDetail(見出し, 名前, 説明, 画像)`: 名前が変わると前の画像から斜めに斬って替わる(10F、線が左から右へ進む。`DrawDetailImageSlashed` で新しい画像を斜めの線より左だけポリゴンで描く)。替わった直後12Fは少し白く光り、文字は10Fで右から入る。
  - `SetDetailNotes({見出し, 中身})`: 画像の下に1行で並べる。今は「目安」(`StageInfo::targetClearSec`)と「自己ベスト」(`ResultScene::LoadBestScore` を public にした。無ければ ―)。
  - 画像が -1 なら暗い地に網点・薄い大きな名前・NO IMAGE。値は `MenuUI.cpp` 先頭の `kImage〜` / `kSlash〜`。
- 画像は `data/UI/StageSelect/stage番号.jpg`(番号は StageType、0〜5)。`StageSelectScene` が起動時に全部読み、デストラクタで消す。自己ベストも起動時に1回だけ読む。
  - ゲームで撮った画面(`-shot=`)から切り出した: テスト=白い格子、デモ=箱の街、列車=車内の敵、ステージ1=屋上と夜の街(登場の演出)、チュートリアル=コンテナの間の操車場、トレーニング=赤い部屋。作り直しは `../tools/StageSelectMock/MakeGameImages.ps1`(撮った画面のパスと切り出す範囲が中に書いてある)。
- 確認: Release(x64)のビルドは通った(別のセッションのゲームが動いていたので出力は scratchpad。**プロジェクトの exe はまだ前のまま**、Debug はビルドしていない)。タイトルから入力の記録(`-input=`)でステージセレクトに入り、6ステージ順に送って撮った: 画像・文字・備考の見た目と、斬って替わる動きを確認した。**実際にコントローラーで操作しての確認はまだ**。

### 2026-12-04 シーンごとの BGM(魔王魂)
- 曲は `data/Sound/BGM/` に**配布のファイル名のまま**置く(無い曲は鳴らないだけ。落ちない)。クレジットは「音楽：魔王魂」(まだ画面に出していない)。
  | 名前 | 場面 | 曲 | ファイル |
  |---|---|---|---|
  | Title | タイトル | ガネーシャ | maou_loop_bgm_ethnic26.mp3 |
  | StageSelect | ステージセレクト | alternative | maou_bgm_neorock47.mp3 |
  | Stage_Cyber | ステージ1 | 潜入 | maou_loop_bgm_cyber06.mp3 |
  | Stage_Train | 列車 | survive | maou_loop_bgm_neorock34.mp3 |
  | Stage_Tutorial | チュートリアル | ミッションを解く鍵 | maou_loop_bgm_cyber17.mp3 |
  | Stage_Demo | デモ | アポカリプス | maou_bgm_neorock50.mp3 |
  | Stage_Test | テスト | Under World | maou_loop_bgm_cyber39.mp3 |
  | Stage_Training | トレーニング | 廻廊 | maou_loop_bgm_cyber34.mp3 |
  | Boss | ボス戦 | escape | maou_loop_bgm_neorock30.mp3 |
  | GameOver | ゲームオーバー | 悲しみのモノクロ | maou_bgm_piano22.mp3 |
  | Result | リザルト | スタンバイ | maou_loop_bgm_cyber03.mp3 |
  | SadPiano | (未定・鳴らしていない) | mysterious moon | maou_bgm_piano12.mp3 |
  - ダウンロードは `https://maou.audio/dl/bgm_ethnic26/maou_loop_bgm_ethnic26.mp3` の形(ログインなしは1日5曲まで)。
- `SoundManager`: BGM は `SetCreateSoundDataType(DX_SOUNDDATATYPE_FILE)` で読む(メモリに展開せずファイルから流す。SE は今まで通り展開)。前の TitleBGM などの4曲は読まなくなった(ファイルも無い)。
  - `PlayBgm(name)`: 同じ曲が鳴っていれば何もしない(トレーニングの設定変更・リスポーンで SceneMain を作り直しても続く)。フェード中の同じ曲は鳴らし直す。
  - `ChangeBgm(name, fadeFrames)`: 今の曲をフェードアウトしながら次を鳴らす。曲ごとの音量倍率は Init の表(`kXxxBGMVolumeRate`)。`FadeOutBgm` / `SetBgmVolume` / `ToggleMute` は今の曲の倍率を使う。
  - `SoundManager::Update`(フェード)は `System::Update` から `Application::Run` の毎フレームへ移した(タイトル・メニュー・ポーズ中も進む)。
- 鳴らす所: TitleScene / StageSelectScene / ResultScene / GameOverScene のコンストラクタで `ChangeBgm`(30F)。ステージセレクトで決定したら `FadeOutBgm`。
  SceneMain::Init で `StageInfo::bgm`(追加した欄)を `ChangeBgm`。ボスは `PhaseManager::ApplyBossSettings`(BossAppear で60F、ボス戦の途中からのリスポーンはすぐ)。ポーズ・チュートリアル・トレーニングのメニューはそのまま流す。
- 確認: Debug・Release(x64)のビルドは通った。曲が無い状態で Release の `-bench=300 -stage=3` は最後まで動いた。
- (12/04)5曲を入れた: タイトル・ステージセレクト・ステージ1・ボス・リザルト。**残りの7曲(列車・チュートリアル・デモ・テスト・トレーニング・ゲームオーバー・piano12)はまだ**(1日5曲まで)。
  一時ログで、タイトルとステージ1の曲が読めて再生中になる(長さ127秒・79秒)ことを確認した。耳での確認・ボス・リザルト・フェードはまだ。
  **Debug の exe はこのとき DxLib_Init で失敗して起動しなかった**(Log.txt は2行だけ。変更前の Release は動いた。今回の変更は DxLib_Init より後なので別の原因)。
- (12/04 家)さらに5曲を入れた: 列車・チュートリアル・トレーニング・ゲームオーバー・デモ(ユーザーがログインしてブラウザで落とした。curl ではログインなしの上限で HTML が返った)。ffprobe で全部 mp3 として読めた(128・137・98・117・162秒)。
  **残りはテスト(cyber39)と piano12 の2曲**。ゲームで鳴らしての確認はまだ。

### 2026-12-04 プレイヤーのSE(audiostock)
- 候補の一覧は `tools/AudiostockSearch/player_se_list.md`。ユーザーが選んで自分でダウンロードした WAV(`Downloads\audiostock_<id>.wav`)を
  `tools/SePrep/PrepPlayerSe.sh`(ffmpeg。前後の無音を切る・ピーク -1dB・44.1kHz 16bit)で `data/Sound/SE/Player/` に書き出した。
  - HitSlash(斬撃：武器を突き立てる3 850661。最初はザク 1349970)/ HitBlood(ザシュ 1696828)/ KickUp(1737177)/ HeavyLanding(ドオォーン 1395923、1.5秒からフェードして2.5秒で切る)/
    ChargeSwing(大剣振り下ろし 1738497)/ ChargeWave(衝撃波02 884848)/ Footstep(道路を走る 104457 を 0.27〜6.288秒で切ったループ)/
    FootstepFast(Footstep を atempo=1.3)/ Jump(1735171)/ Land(スタッ 52495)/ WallKick(1561378)/ Die(ドシャァ 1410662)/ HeartBeat(14477、切らない)/ Heal(ピュルルル 85163)
- `SoundManager::Init`: プレイヤーのSEは表(名前・ファイル・音量倍率)で読む。`LoadSoundMem(..., 3)` で同じ音を重ねて鳴らせる。前の自前のスロット(`SeSlot`)と古いプレイヤーのSE(AttackSwordSE・WalkSE・PlayerHit など)は消した。`PlaySE`/`PlaySELoop` は読めていない(-1)音は鳴らさない。
- 鳴らす所: 振り=CSV の seName(`PlayerStateAttack::SwingSeCheck` を戻した。溜め攻撃は `PlayerStateChargeAttack` で1回)/ ヒット=`AttackCol::GetHitSeName`(強・溜め・ガードブレイク・落下系=HitBlood、ほか=HitSlash、必殺技=HitBlood)/
  落下攻撃の着地=HeavyLanding(弱は Land)/ 登場演出の着地=HeavyLanding / Move・FastRun の間=Footstep・FootstepFast のループ / Jump / Fall の着地=Land / WallKick / 死亡=Die(アニメ 0.5 で。`kFallSeRate` 仮)/
  `LowHpInkUI` が効いている間=HeartBeat のループ / `Player::Heal`=Heal
- `ComboChain01.csv` の seName: チャージ攻撃1=ChargeSwing、チャージ攻撃2=ChargeWave、切り上げ攻撃2=KickAirSE(KickUp.wav)。
- ガードの音(ユーザーが入れた `data/Sound/SE/Player/` の mp3): GuardHit=`ガードヒットse.mp3`・GuardHit2=`ガードヒットse (2).mp3`(交互に)・GuardParry=`ガード弾きse.mp3`。
  `EnemyBase::PlayGuardSe(isParry)` で鳴らして「この当たりはガードされた」の印を付け、`AttackCol` は `OnDamageInterFace` の後に `TakeHitGuarded()` を見て斬った音(HitSlash など)を鳴らさない。
  鳴らす所: ガードに入った当たり(EnemyBase・R0・R1・Kingmech の OnDamage)/ `EnemyGuard::OnGuardHit` の受けた・スキル弱の途中=GuardHit、弾き(EnemyParry へ)=GuardParry、ガードブレイク=GuardParry＋斬った音。
- 振りのSEを回数分鳴らす: CSV の列 `seFrameRate`(割合)を **`seFrame`(フレーム。当たり判定と同じ数え方)** に変え、`seFrame`・`seName` を `;` 区切りで複数書けるようにした(名前が1つなら全部同じ音)。
  `ComboNode::swingSes`(フレーム＋名前の並び)、`PlayerStateAttackBase::UpdateSwingSe` が `m_nextSwingSe` の番号を進めながら過ぎた分を鳴らす(通常の攻撃・溜め攻撃で共通。段が変わったら 0 に)。
  今までの割合はアニメの長さ(`data/Player03.mv1` を測った。endFrame があればそこまで)を掛けてフレームに直した。複数回当たる行(強攻撃1・空中弱5・スキル弱1/2・空中スキル弱1・地上弱スキル1〜3・切り上げ攻撃3)は**仮で各当たり判定の2フレーム前**。
  地上強攻撃2・3 は元の 0.35 を直すと 17.5・20.3 で、当たり判定(6・4)より後に鳴る(前からそう)。
- 確認: Debug のビルドは通った。**動かしての確認はまだ**(ゲームが無くても DxLib の二重起動の検査で止まった)。見ること: 音量のバランス・死亡の音のタイミング・ポーズ中も心音が鳴り続ける・ガードブレイクに弾きの音でよいか・振りの音のフレーム。

### 2026-12-04 演出中にポーズが開けない理由と、開けるようにするときの注意(調べただけ・コードは未変更)
- **理由**: 専用の判定は無い。演出(`BattleManager::SetIsEventPlaying(true)`。登場演出・Kingmech のトドメ・列車のエンディング・チュートリアルの締め)の間、`SceneMain::NormalUpdate` の最初で `Input::SetInputBlocked(GetIsEventPlaying())` → `Input::Update` が `m_inputData` を全部 false にする。ポーズの判定(`IsTriggered("Start")`、トレーニングの設定メニューも)はその入力を見るので開かない。
- **開けるようにする(ユーザーの希望。まだ作っていない)**: Start の判定だけ生の入力(`m_rawInputData`)を見る。
  - 一緒に止まるので問題ないもの: 4つの演出のタイマー・フェーズは Update の中で数えている(実時間の時計は使っていない)。エフェクト・アニメ・`BossFinisherCamera` も SceneMain の Update の中。演出の中で音・動画は鳴らしていない。リザルトへの暗転(`FadeOutUpdate`)はポーズの判定を通らない。
  - **直す所1**: `PauseScene::NormalUpdate` は自分で `input.Update()` するが、`m_isInputBlocked` が SceneMain が立てたまま残るので、**演出中に開くとポーズの操作ができず出られない**。ポーズを開くときにフラグを下ろす(閉じれば次のフレームで SceneMain が立て直す)。
  - **直す所2**: ポーズを開くとき今のカメラの `Exit()` を呼んで `SetPhotoCamera()` している(SceneMain.cpp の Start の所)。`BossFinisherCamera::Exit` は空なので大丈夫。ほかの演出カメラ(登場演出・列車のエンディング・チュートリアルの締め)の Exit はまだ見ていない。
  - そのほか: 開いた時点で鳴っている SE は最後まで鳴る(ふだんのポーズと同じ)。演出中にフォトモード・ステージ編集にも入れるようになる(演出は止まったままカメラだけ動く)。

### 2026-12-04 ステージセレクトからテスト・デモを外した
- `StageSelectScene.cpp` 先頭の `kSelectStages`(列車・ステージ1・チュートリアル・トレーニング)だけを出す。`s_cursor` はこの並びの番号、`GetCursorStage()` で StageType にする。
- `StageType` の enum・`kStageInfos`・`-stage=番号`・画像 `stage番号.jpg`・自己ベストの番号は今まで通り(テスト・デモのデータも残っている)。
- Debug(x64)でビルドは通った。Release は exe が起動中でリンクできなかった。ゲームでの確認はまだ。

### 2026-12-05 BGM を audiostock の曲に入れ替えた
- 選んだ経緯は `../tools/AudiostockSearch/bgm_candidates.html`。ダウンロードした WAV(`Downloads/audiostock_番号.wav`)を ffmpeg で ogg(`-q:a 6`)にして `data/Sound/BGM/as_場面_番号.ogg` に置いた。WAV の元は git に入れていない。
- `SoundManager::Init` の表: Title=1083450(ピアノ)/ TitleAfter=1285588(和太鼓)/ StageSelect・Stage_Training=1134207 / Stage_Cyber=1572206 / Stage_Train=1191122 / Stage_Tutorial=849928 / Boss=152401 / Result=174765 / GameOver=832333。Stage_Demo・Stage_Test・SadPiano は魔王魂のまま。
- `BgmEntry::isLoop`(`m_bgmLoops`)を足した。GameOver(10秒のジングル)だけ false で、1回だけ流れる。
- タイトル: ロゴを斬った瞬間(`kImpactFrame`)に `StopBgm`、20F の無音のあと(`kAfterBgmFrame`)に `TitleAfter`。A で演出を飛ばしたときも `TitleAfter` にする。ピアノが流れるのはフェードインからロゴを斬るまでの約1.5秒だけ。
- Debug・Release(x64)のビルドは通った。**音は聞いていない(ゲームで鳴るか・音量のバランス・ループのつなぎ目の確認はまだ)**。

### 2026-12-05 血殺の一撃に当たった敵は死ぬ
- `AttackData::isKessatsu`。`AttackCol` が `OnDamage` を呼ぶ前に `IsKessatsuHit`(必殺技の判定・スキル血殺の一撃。前から血殺を始めていた条件と同じ)で入れる。
- `EnemyBase::OnDamage`: isKessatsu なら HP を0にして、あとは今までの HP0 の処理(地上はその場で `EnemyDie`、空中・打ち上げは `m_isDieOut` で着地したら死ぬ)。ガード中でも通す。
- ボス(R0 / R1 / Kingmech)は `OnDamage` を自分で持っているので対象外(一撃では死なない)。
- Debug・Release(x64)のビルドは通った。**ゲームでの確認はまだ**。

### 2026-12-05 UI の SE(audiostock)を鳴らすようにした
- 決めた19件は `../tools/AudiostockSearch/ui_se_list.md` の先頭。19件とも落として `data/Sound/SE/UI/` に置いた(MP3 で落ちたので、スクリプトは WAV が無ければ MP3 を読む)。
- 落としたら `bash ../tools/SePrep/PrepUiSe.sh`(Downloads の `audiostock_番号.wav` → `data/Sound/SE/UI/名前.wav`。無音を切る・ピーク -1dB。長い物は切る: TitlePress 3秒・ResultBrush 最初の1.2秒・TitleFire 40秒モノラル)。
- `SoundManager::Init` の `uiSes`(フォルダ `data/Sound/SE/UI/`、音量は .cpp 先頭の `kMenuSEVolumeRate` など)。焚き火(TitleFire)だけ長いのでバッファ1。
- 鳴らす所:
  - `MenuUI::SetCursor`(カーソルが変わったら Cursor。画像モード=ステージセレクトは ImageSwitch。`m_frame` が0の間=開いた直後は鳴らさない)・`MenuUI::StartDecide`(Decide)・`TrainingMenuUI::StartValueChange`(ValueChange)。ステージセレクト・ポーズ・トレーニング・カメラ設定は全部これ。
  - Cancel: ステージセレクトの B・カメラ設定の B/Start・チュートリアルの B。PauseOpen/PauseClose: ポーズ(コンストラクタ / `Decide` の ReturnGame)・トレーニングメニュー(Init / `Close`)。
  - PageTurn: `TutorialScene::ChangePage`(開いたときも)。
  - タイトル: TitleFire と TitleWind(風、audiostock 54870。音のある 0.5〜14秒を切って継ぎ目をフェード、13.5秒。音量 `kTitleWindSEVolumeRate` 0.5)をループ(デストラクタで止める)、`kSlashFrame` で TitleSlash、PRESS の後の A で TitlePress。スキップしたときは斬る音は鳴らない。
  - リザルト: `ResultUI::PlayTimedSe`(1フレームずつ進んだときだけ。Skip で飛んだ分は鳴らさない)。5項目が出る=ResultWrite、総合=ResultBrush、数字が止まる(技・殺・時・総合)=ResultCount、ハンコ(`kStampStart + kStampLen*4/5`)=RankDrum、S以上は RankS も。
  - ゲームオーバー: コンストラクタで GameOver(BGM と重なる)。
  - GaugeFull: スキル1回分たまった瞬間(`SkillButtonUI`)・必殺技が満タンになった瞬間(`PlayerHUD::m_lastUlt`)。
  - Buzzer: `Player::CanSkillAttack(true)` でゲージが足りないとき(LB+X/Y を押したとき)。
- Debug・Release(x64)のビルドは通った。**ゲームで鳴らしての確認はまだ**(音量・タイトルの斬る音のタイミング)。

### 2026-12-05 プレイヤーの被弾エフェクト(白い閃光＋破片・カメラの揺れ・赤い縁)
- モック(`../tools/HitMock/`)で C ＋カメラの揺れ＋縁を赤く(当たった方向ではなく画面の縁全体)に決めた。
- `Player::OnDamage` のダメージが通った所(無敵時間でないとき・死亡の判定の前)で:
  - `EffectManager::Play(AsyncData::PlayerDamageEffect, 足元+100, 0, 20)`。エフェクトは `data/Effect/Player/PlayerHit.efk`(1/20で作成。白い光の芯・十字の筋2本・白い破片が飛ぶ、約20F)。テクスチャは同じフォルダの `Texture/`(HitGlow / HitStreak / HitShard)。元データは `../EffectTools/PlayerHit/PlayerHit_v1/`、破片の画像は `gen_shard.ps1`。System の LoadCommon で読む。
  - `CameraManager::StartCameraShake(kCameraShakePower 9, kCameraShakeTime 10)`(`Player.cpp` 先頭。使われていなかった定数を流用した)。
- 赤い縁 `UI/Effect/DamageEdgeUI.h/.cpp`(UIBase 継承、Front、vcxproj/filters と `UIManager::InGameInit`(LowHpInkUI の後・画面の血と HUD の前)に登録): `Player::GetDamageTakenCount()` が増えたら 3F で濃くなり 47F で消える。画像は `data/UI/HUD/damage_edge.png`(640x360 を画面いっぱいに引き伸ばす。中心は透明、縁ほど暗い赤)。作り直しは `../tools/HitMock/MakeDamageEdge.ps1`(**PowerShell は変数名の大文字小文字を区別しない**ので `$W` と `$w` は同じ変数になる。最初これで画像が空になった)。
- 確認: Debug・Release(x64)のビルドは通った。一時コードで90Fごとに被弾させてステージ1で撮った(閃光・破片・揺れ・赤い縁。`../tools/HitMock/game/game_hit_2f.png`・`game_hit_24f.png`。一時コードは消した)。**実際に敵の攻撃を受けての確認はまだ**(縁の濃さ・揺れの強さ、ジャスト回避や連続の被弾との重なり)。SE は今もコメントアウトのまま。

### 2026-12-05 タイトルで A を押したときの PRESS A BUTTON の変化
- 案はモック `../tools/TitlePressMock/` で比べて **A 白く光って抜ける**(メニューの決定 10a と同じ動き)に決めた。
- `UI/Title/TitlePressUI`: `Decide()` を `TitleScene::NormalUpdate` の決定(SE TitlePress の所)で呼ぶ。16F で 1.22 倍まで大きくなりながら消える(濃さは (1-t)^2)、最初の 6F は強く光る。文字を8方向にずらして加算してにじませ、`data/UI/Menu/glow.png` を横に伸ばして加算で光の帯。画面の暗転(30F)と同時に進む。値は .cpp 先頭。
- 確認: Debug・Release(x64)のビルドは通った。**ゲームで押して見る確認はまだ**。

### 2026-12-05 起動直後に終わっていた件・一時コード [TEMP_TRAIL] を消した
- `Application.cpp` で `DxLib_Init()` の行が前の行の `//[TEMP_TRAIL]` のコメントの後ろにつながって1行になり、`{ return false; }` だけが残って起動直後に終了コード -1 で終わっていた(ビルドはエラー・警告なしで通る)。12/04 のコミットの後、今日 Application.cpp を触ったセッションの編集で壊れたらしい(どれかは特定していない)。
- ダッシュ・ジャンプのエフェクトを撮る一時コード [TEMP_TRAIL] を全部消した: `Player.cpp`(`g_trailCapture`・Update の最初の `-trailtest` / `-dashtest`)、`SceneMain.cpp`(`Log/trail_%03d.png` の保存)、`Application.cpp`(`-dashtest` の二重起動の許可)。`-trailtest` / `-dashtest` はもう使えない。
- Debug・Release(x64)のビルドは通った。両方 `-bench=180` で起動して正常終了。

### 2026-12-06 トレーニングでもポーズ(カメラ設定・フォトモード)を開けるようにした
- `SceneMain::NormalUpdate`: トレーニング中は **Start = 設定メニュー(TrainingMenuScene)、View ボタン(入力名 `"="`、キーボードは V)= ポーズ(PauseScene)**。`"="` はそれまでどこからも使われていなかった。
- フォトモード・ステージ編集中(`isFreeCamera`)は、トレーニングでも Start でポーズを開く(ポーズに戻ってフォトモードを抜けられるように)。
- Debug・Release(x64)のビルドは通った。**ゲームでの確認はまだ**。
- (追記)トレーニングの設定に**「敵の油断」(OFF / ON、最初は OFF)**を足した(敵の欠損の下)。`TrainingManager::Settings::enemyUnaware`、`TrainingMenuScene` の `MenuItem::EnemyUnaware`。
  - ON なら `TrainingManager::SpawnSlot` で敵を出すたびに `SetIsPlayerFound(false)`(暗殺できる)。**ボス(`IsBoss()`)は対象外**。
  - 気付くのは攻撃を受けたときだけ(Idle で出すので視界では気付かない)。敵の動きが「攻撃する」「通常」でも、殴るまでは暗殺できる。
  - Debug・Release(x64)のビルドは通った。**メニューの見た目(9項目)・ゲームでの暗殺の確認はまだ**。

### 2026-12-09 攻撃判定が有効になった最初のフレームに古い位置で当たっていた件
- 症状: 弱コンボの初段を当てたあと逆を向いて振ると、描かれた判定の球は逆側にあるのに、初段の敵に当たることがあった。
- 原因: `CollisionManager::ApplyAdjustments` が無効なコライダーの `ApplyPos` を飛ばしていたので、無効の間の攻撃判定は作ったときの位置(`ColInit` の pos = その段に入ったときのプレイヤーの位置)のまま。有効になったフレームの当たりはその古い位置で調べ、そのあと `ApplyPos` で正しい位置に動いてから描かれていた。
- 直したこと: `ApplyAdjustments` で、無効でも `AttackCol`(と派生: FixedAttackCol・SkillAttackCol)は `ApplyPos` を呼ぶ。キャラの体は今まで通り無効なら動かさない(登場演出などで体を無効にして SetPos で動かしているため)。
- 判定は半径150・前へ50+30なので、それでも体の後ろに約70はみ出す(前からの作り)。
- Debug・Release(x64)のビルドは通った。**ゲームでの確認はまだ**。

### 2026-12-09 スキル攻撃のヒット音を分けた
- `AttackCol::GetHitSeName`: `SkillHeavyAttack`(LB+Y・空中スキル)・`SkillLightAttack`(LB+X)は `HitSkill`。`SoundManager::HasSE` で読めていなければ今まで通り `HitSlash`。
- `SoundManager` のプレイヤーのSEの表に `HitSkill` = `data/Sound/SE/Player/HitSkill.wav`(音量 `kSkillHitSEVolumeRate` 1.5)。**ファイルはまだ無い**(入れれば鳴る)。
- スキルの着地の衝撃(`ImpactSkillAttack`)と血殺の一撃は今まで通り `HitBlood`。
- Debug・Release(x64)のビルドは通った。音は聞いていない。
- **強スキルのヒット音が変になる原因(推定・未修正)**: スキル弱1(index 16)は上昇(moveSpeedY 30)で区間が2つなので `m_dropAttackCol` が作られ、上昇中は `AttackMoveMent` が毎フレーム `UpdateDropAttackWindow` を呼ぶ。これは区間0を見ないので `m_lastAttackWindow` を毎フレーム -1 に戻す。
  そのあと `UpdateSkillAttackCol` → `UpdateAttackWindow(m_skillAttackCol)` が区間0(9.6〜19)を毎フレーム「新しい区間」と見て `ClearHitIds` するので、**区間0の間ずっと毎フレーム当たり直す**(ダメージもヒット音も毎フレーム。音は3つのバッファで鳴らし直しになる)。
- (追記)**直した**: `PlayerStateSkillAttack::Enter` で、スキル弱1(16)だけ `CreateSkillAttackCol` の後に `ReleaseDropAttackCol()` で `m_dropAttackCol` を消す(多段は分身の判定 `m_skillAttackCol` が出す)。`ReleaseDropAttackCol` は `ReleaseAttackCol` から切り出した。
  区間0で毎フレーム当たっていた分がなくなるので、**この段のダメージは減る**。Debug・Release(x64)のビルドは通った。**ゲームでの確認はまだ**。

### 2026-12-10 確殺の音(アニメのフレームで鳴らす)・ヒット音の入れ替え
- 確殺の SE 5つ(`data/Sound/SE/Player/PartBrokenReady / Stab / Dash / Head / EndSwing.wav`、元は audiostock の 1620460 / 1554185 / 131963 / 643694 / 1620463。`tools/SePrep/PrepPlayerSe.sh` で整えた)を `SoundManager` の `playerSes[]` に登録(音量 `kPartBrokenSEVolumeRate` 1.5)。
- `PlayerStatePartBrokenKill.cpp` 先頭の `kSeList`(パターン・何番目のアニメか・アニメのフレーム・SE名)で鳴らす。`UpdateSe()` がアニメの Update の後で見る。Shortは2つのアニメをつなぐので `m_animStep`(0=Combo_Attack_01_01、1=Assasin04)。
- フレームは刀の先・手の動きを1フレームずつ測って決めた(scratchpad の setiming。probe と同じ刀の先の位置):
  - A: 構え 5F(Combo_Attack_01_01 の振りは 6〜10F が速い) / 突き刺す 21F(Assasin04。刀が前に出きるのが22F、止まるのが25F) / 首 37F
  - B(RunSlashFinisher): 構え 9F(刀を下ろす 9〜12F) / 一閃 22F(刀の先が一番速いのが23F) / 首 39F / 終わり際 82F(このアニメに納刀は無い。64〜76F で血振り、82〜93F で振り直し。最初は納刀の音 1620449 を 88F→92F で鳴らしていたが、振り直しの風切り 1620463(刀を振る音 弱・余韻あり)に替えた。音の一番強い所が頭から約0.1秒なので、刀の先が一番速い 87〜88F に合うよう 82F)
- 必殺技・血殺のヒット音を HitSlash に、`GetHitSeName` の default(弱攻撃など)を HitBlood にした(強攻撃などは HitBlood のまま)。
- Debug・Release(x64)のビルドは通った。**音は聞いていない**。

### 2026-12-10 スキルを出した音・スキルのヒット音を決めた
- `tools/AudiostockSearch/skill_se.html` で選んだ(弱・強共通): スキルを出した音 = audiostock 1160530「魔法効果のある剣の攻撃音」→ `SkillStart.wav`、ヒット音 = 1587691「斬撃 ジャキーン 砕け散る技系」→ `HitSkill.wav`。
- (12/10)ファイルを置いた(`SkillStart.wav` 1.40秒・`HitSkill.wav` 1.75秒)。作り直すときは `Downloads` に `audiostock_1160530` / `audiostock_1587691`(wav か mp3)を落として `bash tools/SePrep/PrepPlayerSe.sh` を流すと `data/Sound/SE/Player/` にできる(2行を足した)。
- `SoundManager`: 使っていなかった `SkillAirSE` を `SkillStart`(`SkillStart.wav`、音量 `kSkillStartSEVolumeRate` 1.5)に置き換えた。ファイルが無い間は鳴らないだけ。
- `PlayerStateSkillAttack::Enter` で `SkillStart` を鳴らす。打ち上げから自動でつながるスキル1(16)では鳴らさない(LB＋Y は打ち上げのときに1回)。弱スキルは段ごと(押すたび)に鳴る。
- Debug・Release(x64)のビルドは通った。音は聞いていない。

### 2026-12-10 ステージセレクトの文字(チャプター)
- 備考の「目安」(クリアの目安時間)を消した。備考は自己ベストだけ。`targetClearSec` はリザルトのタイムの満点で使うので残している。
- 並びを チャプター0 列車 → チャプター1 チュートリアル → チャプター2 ステージ1 → トレーニング にした(`kSelectStages`)。
- `StageInfo::chapter`(最後の欄、無ければ nullptr)を足した。名前(`name`)をチャプターの名前にした: 列車「闇路の鉄棺」・チュートリアル「影渡りの操車場」・ステージ1「紅雨の機巧都市」。
  - 一覧は「チャプター0　闇路の鉄棺」、右のパネルの見出しは「チャプター0」(チャプターでなければ「詳細」)、大きい字は名前だけ。
  - `name` はリザルトの見出し・ポーズの記録にも出るので、そちらもチャプターの名前になる。
- Debug・Release(x64)ともビルドは通った。**画面での確認はまだ**(一覧の幅に収まるか)。
- (追記)説明(`description`)を道順から**あらすじ2行**に変えた(`\n` で改行。`MenuUI::DrawWrapText` が `\n` で改行するようにした)。
  `StageInfo::highlight`(最後の欄)を足し、備考に「見どころ」として出す(列車「基本的な戦闘」・チュートリアル「壁キック・壁走り・暗殺」・ステージ1「強敵 キングメカ」・トレーニング「敵や設定を変えて練習」)。備考は 見どころ → 自己ベスト の順。
  Debug・Release のビルドは通った。画面での確認はまだ。
- (追記)**一覧の文字が枠からはみ出していた**(「チャプター0　闇路の鉄棺」が長い)ので、一覧の項目を2段にした: 上に小さい字で `StageInfo::chapterLabel`(最後の欄。「CHAPTER 0」など)、下に名前。
  - `MenuUI::SetItemLabels`。札が1つでもあると項目の間隔・高さが `kItemPitchLabeled`(66)/`kItemHeightLabeled`(58)になる(`ItemPitch()` / `ItemHeight()`。ポーズなど札の無いメニューは今まで通り 44/36)。
  - 項目の文字は `kItemClipRight`(404)より右を切るので、長い名前でも枠からは出ない。
  - 右のパネルの見出しは今まで通り `chapter`(「チャプター0」)。
  - 確認用に起動の引数 `-select`(ステージセレクトだけを音なしで開く)を足した(`Application::Run`)。
  - Debug・Release(x64)のビルドは通った。`-select` で開いて画面を撮り、一覧が枠に収まることを確認した(カーソルを動かしたとき・決定の演出は見ていない)。

### 2026-12-10 チャプター0(列車)のエンディングのクレジットを2枚にした
- `EndingUI::DrawCredit` の `kCredits` を仮の3枚から2枚に: `Chapter 0` / `YAMIJI NO TEKKAN`(闇路の鉄棺) → `Developed by` / `TAIKI HIRAO` → ロゴ。`TunnelEnding.cpp` の `kCreditNum` を 3→2(**2つの数を合わせること**)。そのぶんロゴが258F早く出る。
- 文字は1バイトずつ描くので半角の英字だけ(日本語を出すなら `DrawCreditLine` を2バイトの文字で切らないように直す)。
- Debug・Release(x64)のビルドは通った。**画面での確認はまだ**。
- (追記)文字の真ん中を横切る赤い線(はみ出す横線2本)を消した。暗い走査線は残した。
- (追記)エンディングのロゴでもタイトルの斬る音(`TitleSlash`)を鳴らす: `TunnelEnding` の Logo の `kLogoSlashSeFrame`(30F、EndingUI の斬り口の光 `kLogoCutStart` と同じ)。

### 2026-12-10 演出中のBGM(登場は無音・列車のエンディングは別の曲)
- 登場演出(ステージ1・チュートリアル、リスポーン以外)の間は無音。`SceneMain::Init` で前の曲をフェードアウトして、ステージの曲の名前を `m_startMovieBgm` に入れておく。`NormalUpdate` でイベント中でなくなったら(登場演出の `PlayerStateStartMovie::Exit`)頭から流す。
- 列車のエンディング(`TunnelEnding`): 出口が見え始めたら(Approach)ボスの曲を120Fでフェードアウト、トンネルを抜けた瞬間(WhiteOut)に `"Ending"` を流す。スキップしたら暗転(30F)に合わせてフェードアウト。リザルトに入ると今まで通りリザルトの曲に替わる。
- `SoundManager` に `"Ending"`(音量の倍率 `kEndingBGMVolumeRate`)。**曲は仮で魔王魂のピアノ(`maou_bgm_piano12.mp3`、`SadPiano` と同じ)**。決まったらファイル名を替える。
- ボス戦・ボス撃破後のBGMはまだ決めていない(案: 撃破の瞬間に止める→ジングル、など)。
- Debug・Release(x64)のビルドは通った。**ゲームでの確認はまだ**(音を出していない)。
- (追記)登場演出とエンディングの落下に風の音と落下の音を足した。
  - 風 `"FallWind"`: タイトルの風(`TitleWind.wav`)と同じ音を別に読んだもの(タイトルの止める処理とぶつからないように)。ループ。
  - 落下 `"FallRush"`: `data/Sound/SE/Player/FallRush.wav`(3秒、だんだん強くなるゴォォ＋服のばたつき)。買った音ではなく `../tools/SePrep/MakeFallSe.sh` でノイズから作った仮の音。
  - 登場(`PlayerStateStartMovie`): 始まりから風。屋上はジャンプした瞬間、チュートリアル(空から落ちる)は始まりから落下の音。着地で落下の音を止め、風は60Fで消す。BGMは今まで通り演出が終わってから。
  - エンディング(`TunnelEnding`): 列車から飛び出した瞬間(`StartJump`)に風と落下の音。暗転(`kJumpBlackStart` から24F)に合わせて消す。スキップでも消す。エンディングの曲は止めていない(重ねて鳴る)。
  - 音量の倍率は `SoundManager.cpp` 先頭の `kFallWindSEVolumeRate`(0.8) / `kFallRushSEVolumeRate`(0.7)。Debug・Release のビルドは通った。**音はまだ聞いていない**。
- (追記)**チャプター2(ステージ1)の登場で屋上から跳ぶ所の音**(`PlayerStateStartMovie::UpdateLeapSound`): 体が浮く瞬間(`kLiftOffFrame`)に `Jump`＋`WallKick`(強く蹴る)＋落下の音 `FallRush`、4F後(`kLeapWhooshDelay`)に風切り `KickAirSE`、振りかぶったとき(`StartAttackAnim`)に空中強攻撃の振り `AttackSwordAirSE`。前は落下の音だけをアニメの始まりで鳴らしていた。チュートリアル(空から落ちる)は変えていない。ビルドは通った。音はまだ聞いていない。
- (追記)**列車のエンディングの曲を audiostock の 1654703「エレクトロ和風オープニング曲」に決めた**(ユーザーが `tools/AudiostockSearch/bgm_candidates.html` で選んだ)。曲の途中、盛り上がりの手前から流す。ボス戦は今の 152401 のまま。ボス撃破後は合う曲が無く、SE だけにするかもしれない(まだ決めていない)。
  - `SoundManager` の BGM の表に `startMs`(流し始める位置、ループもそこに戻る `SetLoopPosSoundMem`)を足した。`PlayBgm` は `SetSoundCurrentTime` の後に `PlaySoundMem(..., FALSE)`(頭に戻さない)。ほかの曲は0なので今まで通り。
  - `Ending` は `data/Sound/BGM/as_ending_1654703.ogg`(**まだ買っていない・ファイルが無いので今は無音**)。始める位置は `kEndingBgmStartMs`(80000 = 1:20、**仮**。耳で決めていない)。ビルドは通った。
- (追記)**ボス撃破後は曲なし(SE だけ)に決めた**。Kingmech のトドメ(`KingmechFinisher::Enter`)でボスの曲を30F(`kBossBgmFadeFrame`)で止める。トドメの演出は今も SE がほぼ無い(仮)。ビルドは通った。音はまだ聞いていない。
- (追記)**Kingmech のトドメの SE を決めた**(`tools/AudiostockSearch/finisher_se.html` でユーザーが選んだ。左右に割れる音はいったん無し)。`KingmechFinisher` で鳴らす: Enter(膝をつく)`FinisherPowerDown` 825646 / Stance `FinisherCharge` 191123 / Rise `FinisherJump` 1737526 / Dive `FinisherDive` 758330 / Kessatsu(着地して止める)`FinisherSlash` 1506040。`tools/SePrep/PrepPlayerSe.sh` にも足した。**まだ買っていない・ファイルが無いので今は鳴らない**(PlaySE は無ければ何もしない)。ビルドは通った。
- (追記)トドメの SE 5つを買って `data/Sound/SE/Player/Finisher*.wav` に入れた(PrepPlayerSe.sh の Finisher の行だけ流した)。長さ: PowerDown 9.1秒(長い)/ Charge 2.8 / Jump 0.5 / Dive 2.2 / Slash 2.4。ゲームではまだ聞いていない。列車のエンディングの曲 1654703 はまだ無い。
- (追記)`FinisherPowerDown.wav` を2秒で切った(1.2秒からの0.8秒で消す。PrepPlayerSe.sh の行に書いた)。
- (追記)列車のエンディングの曲を入れた(`data/Sound/BGM/as_ending_1654703.ogg`、元の mp3 を ffmpeg の libvorbis -q:a 5 で ogg に)。音の大きさを測ると 63.5〜77秒が静かな間奏で、79.0秒で盛り上がる。曲はトンネルを抜けて白くなる所(WhiteOut の始まり)から流れ、霧が半分晴れるのが約220F(3.7秒)後なので、`kEndingBgmStartMs` を 75000(盛り上がりの4秒前)にした。ゲームではまだ聞いていない。
- (追記)**トドメの SE がずれていたのを直した**。実時間の長さ: 膝をつく 0.5秒 → 構え 1.17秒 → 跳ぶ 0.25秒 → 頂点 0.35秒 → 急降下 約0.13秒＋着地の斬り 約0.13秒 → 止め絵 0.83秒。音のほうが長く、一番大きい所が場面とずれていた。
  - Charge: 2.5秒かけて高まる音で、跳ぶ瞬間より後に頂点が来ていた → 頭を1.35秒切って、頂点を跳ぶ瞬間に合わせた。Dive: 0.7秒後に頂点で着地の後まで鳴っていた → 頭を0.45秒切って着地で一番大きく、0.8秒で消す。PowerDown: 構えの溜めと重なる → 1.2秒で消す。Slash: 止め絵(Kessatsu)ではなく振り始め(Strike)で鳴らす(頂点は約0.1秒後=着地の手前)。切り方は PrepPlayerSe.sh の行に書いた。
  - Debug はビルドした。Release はゲームが起動中で exe を書き換えられなかった(Slash の場所の変更が入っていない。wav は入っている)。ゲームではまだ聞いていない。
- (追記)斬る音が急降下の音(758330)に埋もれていた(どちらも着地で一番大きかった)。ユーザーの指定で、**斬る音を 1653386(必殺・破壊力抜群の重い一撃#3)に、758330 は左右に分かれる音(Split の始まり `FinisherSplit`)にした。急降下の音は無し**。1653386 はまだ落としていないので、それまでは前の 1506040 の FinisherSlash.wav のまま。Debug・Release ともビルドした。ゲームではまだ聞いていない。
- (追記)1653386 を FinisherSlash.wav に入れた(2.0秒。0.1〜0.2秒で一番大きく、振り始めから着地まで約0.13秒なので着地あたりで頂点)。ゲームではまだ聞いていない。
- (追記)暗殺・確殺で Y を押した瞬間の SE の候補ページ `tools/AudiostockSearch/execpress_se.html` を作った(①鋭い金属音10・②鯉口/握る6・③重ねる時が止まる音5)。今は暗殺(地上・空中)に SE が1つも無く、確殺は 5F(A)/9F(B)に構える音 PartBrokenReady が鳴る。鳴らす場所はどちらもステートの Enter の予定。まだ決めていない。
- (追記)暗殺・確殺で Y を押した瞬間の SE を入れた: ユーザーが落とした 83171(チャキーン！斬撃・決定音・派手、0.85秒)を `ExecutePress.wav` に。地上暗殺・空中暗殺・確殺の Enter で鳴らす(音量は確殺と同じ kPartBrokenSEVolumeRate)。ページで印が付いていたのは 1199847 だったが、落としてあったのは 83171 だったのでこちらを使った。Debug・Release ともビルドした。ゲームではまだ聞いていない。
- (追記)**空中暗殺の SE(仮・今ある音の流用)**: `PlayerStateAirAssasin` に4つ。Enter(押した瞬間の ExecutePress と同時)=風切り `AttackSwordAirSE`(敵へ飛びつく)/ Approach→Move=`Land`(敵に取りつく)/ Move→Execute=`PartBrokenStab`(首を落とす。敵の頭が取れるのと同じフレーム)/ Execute の終わり(床と画面の血)=`HitBlood`。タイムスケール0.7なので実時間で 取りつく約0.27秒・首約0.6秒・血約1.05秒後。専用の音はまだ選んでいない。Debug・Release ともビルドした。ゲームではまだ聞いていない。
- (追記)空中暗殺の専用の SE の候補ページ `tools/AudiostockSearch/airassasin_se.html` を作った(①飛びつく6・②取りつく7・③首を落とす7・④血5)。まだ決めていない。
- (追記)**空中暗殺の SE を差し替えた**(ユーザーが落とした物): 飛びつく=1737050 `AirAssasinLeap`(0.67秒、0.2秒で一番大きい)/ 取りつく=1657031 `AirAssasinGrab`(ドシャァ、0.92秒)/ 首を落とす=643692 `AirAssasinKill`(1.33秒、0.2秒で一番大きい)。血(④)は落としていないので仮の `HitBlood` のまま。
- (追記)**部位破壊の SE** を入れた: 326878 ナイフでグショッと突き刺す `PartBreak.wav`(0.57秒)。`EnemyBase::OnDamage` の `PlayPartBreakBlood()` の直後で鳴らす(音量は kHeavyHitSEVolumeRate)。ヒットの音と同時に鳴る。Debug・Release ともビルドした。ゲームではまだ聞いていない。
- (追記)**空中暗殺の SE のタイミングを直した**: 段階(Approach/Move/Execute)の切り替わりではなく、プレイヤーのアニメ(Assasin02 = Ninja_Chudan_Attack_RunSlideUnderbellyCut)のフレームで鳴らす(`UpdateSe`、`kSeList`)。アニメの動きを測った(scratchpad の airprobe): 腰が落ちるのが8〜9F、刀を振り下ろすのが24〜26F(手が一番速い)。敵(fromAvobeForwardVictim、速さ1.6)が地面に着くのは約0.36秒。スロー0.7中はアニメが1フレームに0.49進む。取りつく=9F(約0.31秒)、首を落とす=21F(約0.71秒、音の山は約0.9秒=振り下ろした所)。前は首の音が0.6秒(手を上げている途中)で鳴っていた。飛びつく(押した瞬間)と血(Execute の終わり 約1.05秒)はそのまま。
  - **見た目のずれ(未対応)**: 敵の頭が取れて首の血が出るのは Execute に入った約0.6秒で、プレイヤーが振り下ろす(約0.85秒)より先。
  - awk で書き換えると CR が落ちる(Git Bash の awk は CR を読み捨てる)。CRLF のファイルを awk で直したら `unix2dos` で戻すこと(今回 PlayerStateAirAssasin.h/.cpp・PlayerStateAssasin.cpp・EnemyBase.cpp を戻した)。Debug・Release ともビルドした。ゲームではまだ聞いていない。
- (追記)**空中暗殺で頭が取れるのを振り下ろした所に合わせた**: `EnemyAirAssasined` の Execute で、止まってから `kHeadBreakFrame`(12F、ゲームのフレーム)待ってから頭破壊と首の血。押してから約0.6秒 → 約0.88秒(プレイヤーのアニメの約26F=刀を振り下ろした所)。首の音の山(約0.9秒)ともそろう。床・画面の血(約1.05秒)はそのまま。Debug・Release ともビルドした。ゲームではまだ見ていない。
- (追記)暗殺・確殺で Y を押した瞬間の音を 18957 シャキーン(斬撃音、決定音)に替えた(`ExecutePress.wav` を作り直しただけ。コードはそのまま)。
- (追記)**必殺技の発動(LT)の SE の候補のページ**を作った: `../tools/AudiostockSearch/ult_se.html`(選んだ物は localStorage `ult_picks`)。演出(`BloodWingActivate`)に合わせて ① 押した瞬間〜血を吸い込む(0〜40F=0.67秒)/ ② 弾ける(40F、白い閃光・血・赤い斬撃)/ ③ 翼が出る(バサッ)。タイトルで選んだ候補で、耳では選んでいない。今は発動の音は鳴っていない。鳴らすなら `Player::StartBloodWingActivate` で ① を、40F 後(`m_bloodWingDelay` が0になって翼を出す所)で ②③ を鳴らす。LT2回の専用必殺技(`PlayerStateUlt`)の音は別(`UltAttackSE` がコメントアウトのまま)。
- (追記)**必殺技の発動(LT)の SE を入れた**: ① 1611507 エネルギーを吸収する技の音 → `UltAbsorb.wav`(1.5秒。頭の無音を切った後の1.25秒から切り出し、高まりが落ちる所を約0.65秒=弾ける40Fに合わせた)を `Player::StartBloodWingActivate` で鳴らす。③ 1587030 ばさっと翼を広げる音 → `UltWing.wav`(0.39秒)を `Player::Update` で `m_bloodWingDelay` が0になった瞬間(翼が出る)に鳴らす(スキルで隠れていた翼が出直すときは鳴らない)。音量は kSkillStartSEVolumeRate。`SetEventWing` の発動演出でも鳴る。② 弾ける音は合う物が無かったので、`ult_se.html` の候補を「斬撃＋衝撃＋血」で探し直した(まだ決めていない)。Debug・Release ともビルドした。ゲームではまだ聞いていない。
- (追記)**必殺技の発動の弾ける音**: 1654872 [シャキーン・ゴワーン]剣閃・剣戟(闇) → `UltBurst.wav`(1.8秒。0.1秒から立ち上がり0.3秒で一番大きい)。翼が出る(40F)の `kUltBurstSeLeadFrame`(10F)前に鳴らす(`Player::Update` の `m_bloodWingDelay` を減らす所)。これで LT の発動は ① 吸い込む → ② 弾ける → ③ 翼 の3つとも鳴る。Debug・Release ともビルドした。ゲームではまだ聞いていない。
- (追記)**血殺・真血殺が当たった音**を 1681468 [ジャキーン]刀剣・閃光(剣戟・鋭い) → `KessatsuHit.wav`(2.8秒、0.15秒で一番大きい)にした。`AttackCol` の `IsKessatsuHit` の中(最初に当たったとき)の `HitSlash` を `KessatsuHit` に替えた。普通のヒットは `HitSlash` のまま。Debug・Release ともビルドした。ゲームではまだ聞いていない。
- (追記)**真血殺の溜め・地上暗殺の SE の候補のページ**を作った(タイトルで選んだ候補、耳では選んでいない)。
  - `../tools/AudiostockSearch/ultcharge_se.html`(localStorage `ultcharge_picks`): `PlayerStateUlt` は 構え(Power_Attack_Start 10F × 0.5倍 = 0.33秒)→ 溜め(Loop 60F = 1.0秒。その22〜58F=押してから0.7〜1.3秒で刀が伸びてカメラが揺れる)→ 1.33秒で本体の一撃。① 構え〜吸い込む / ② 刀が伸びる。鳴らすなら ① は Enter(コメントアウトの UltAttackSE の所)、② は `UpdateBladeGrow` の伸び始め(揺れと同じ所)。
  - `../tools/AudiostockSearch/assasin_se.html`(localStorage `assasin_picks`): 地上暗殺はアニメ Execution_02(56F、速さ0.7)とスロー0.7で、Start(20)・Execute(25)はスロー込みのタイマー。アニメを測った(scratchpad の airprobe): 3〜6F 小さく跳ぶ / 13〜24F 高く跳び上がる(腰が約4m上がる)/ 26〜29F 振り下ろして着地 / 30〜39F 片ひざ / 40〜56F 立ち上がる。敵(Execution_Target_02)は14〜20F で崩れ落ちる。実時間の目安: 寄る 0〜0.48秒 → 跳び上がり・首が取れる 約0.48秒 → 敵が倒れる 約0.6秒 → 着地 約1.0秒 → 1.07秒でスローが戻る。場面は ① 跳び上がる / ② 首を斬る / ③ 首から血 / ④ 敵が倒れる / ⑤ 着地。今は押した瞬間の ExecutePress だけ。
- (追記)**地上暗殺の SE を今ある音の組み合わせで入れた**(ユーザーの希望。新しい音は買っていない): `PlayerStateAssasin` にアニメ(Execution_02)のフレームで鳴らす `kSeList` / `UpdateSe`(空中暗殺と同じ作り)。7F `PartBrokenHead`(首が飛ぶ。山は約0.3秒後=頭が取れる14F付近)/ 8F `AirAssasinLeap`(跳び上がる)/ 19F `AirAssasinGrab`(敵が崩れ落ちる)/ 25F `PartBrokenStab`(振り下ろす)/ 29F `Land`(着地)。押した瞬間の ExecutePress はそのまま。Debug・Release ともビルドした。ゲームではまだ聞いていない。候補のページ `assasin_se.html` は残してある。
- (追記)**真血殺の溜めの SE を入れた**(ユーザーが落とした 806515・1235979)。`PlayerStateUlt::Enter` で `UltChargeAbsorb`(806515 チャージ、エネルギーが溜まる音。1.8秒に切った。だんだん大きくなり、一番大きい所(約1.0〜1.3秒)が本体の一撃(押してから1.33秒)に来る。コメントアウトの UltAttackSE の所)、`UpdateBladeGrow` の伸び始め(揺れと同じ所、押してから約0.7秒)で `UltChargeBlade`(1235979 剣をかざす音・光る音。2回鳴るうちの1回目だけ、0.85秒)。`PrepPlayerSe.sh` に足した。Debug・Release ともビルドした。ゲームではまだ聞いていない。

### 2026-12-11 ポーズに操作指南(今までのチュートリアルを見直す)
- ポーズの「カメラ設定」の下に「操作指南」。カメラ設定と同じくポーズの上に積む(`PauseScene` の `MenuItem::BattleGuide`。ポーズの記録 `m_record` を渡す)。
- `Scene/BattleGuideScene`: 一覧で A を押すと、その id で今の `TutorialScene` を上に積む(閉じると一覧に戻る)。B でポーズへ。積んでいる間は描かない(`m_isChildOpen`。チュートリアルは後ろの画面を写して敷くため。ポーズも同じ)。
- `UI/Menu/BattleGuideUI`(`PauseUI` 継承): 見た目はポーズと同じ。一覧が10項目で下の説明が入らないので、右上の記録の箱のかわりに「内容」(札・中のページの見出し・説明)を出す。
- 一覧の並び・名前・札・説明は `data/Tutorial/BattleGuide.csv`(Shift-JIS。id,name,category,text)。**ゲームで出る順**(チャプター0 列車の 攻撃〜ロックオン → チャプター1 操車場の 次の目的地〜暗殺)に上から並べ、一覧の頭に上から 01〜 の番号をコードで付ける。`DataManager::LoadTutorial` で一緒に読む(`GetBattleGuides()`)。Tutorial.csv に無い id は出さない。**全部いつも出す**(見たかどうかは見ない)。
- 「移動」(Move)はどのステージからも呼ばれず動画も仮なので入れていない。トレーニングのメニュー(`TrainingMenuScene`)には足していない。
- Debug(x64)のビルドは通った。一時コードでデモステージに入力を流し、ポーズ → 操作指南 → スキル → チュートリアル → B で一覧 → B でポーズ、を撮って確認した(一時コードは消した)。

### 2026-12-11 メニューの長押しで項目を進める(全部の選ぶ画面)
- 長押しの仕組みは、カメラ設定・トレーニングの設定メニューにあった `IsRepeat`(押した瞬間と、押して20F後から6Fごとに true。押している長さは各シーンの `m_holdUp` などで数える)。**Input は変えていない**。
- 同じ `IsRepeat`・`kRepeatDelay`(20) / `kRepeatInterval`(6)・`m_holdUp` / `m_holdDown` を、ポーズ・ステージセレクト・操作指南にコピーした。↑↓は長押しで進み、端で反対側へ回るのは押した瞬間だけ(トレーニングと同じ書き方)。**新しいメニューを作るときも同じ形をコピーする**。
- チュートリアルのページ送り(←→)は押した瞬間だけのまま(長押しで動画が次々に頭から流れ直すため)。
- Debug(x64)のビルドは通った。一時コードで操作指南の中で↓を60F押し続け、01 → 09 まで進むのを撮って確認した(一時コードは消した)。ポーズ・ステージセレクトは画面ではまだ見ていない。

### 2026-12-11 雑魚の敵のHPバー(EnemyHpUI)
- デザインはモックで決めた(`../tools/EnemyHpMock/`。形は `enemy_hp_h11_mock.html` の K07「二重の菱＋鋲」、撃破は `enemy_hp_lasthit_mock.html` の L1「研ぎ澄ました一閃」)。
- `UI/Target/EnemyHpUI.h/.cpp`(UIBase 継承、Front)。`UIManager::InGameInit` で LockOnReticleUI の前に登録(EnemyManager を weak_ptr で持つ)。vcxproj/filters に登録した。
  - 敵ごとに `Entry`(weak_ptr・HPの割合・遅れて減る白・当たってからのフレーム・撃破からのフレーム)。毎フレーム EnemyManager の敵を見て足す。ボス(`IsBoss`)・腕(`!IsTargetable`)は出さない(ボスは BossHpUI)。
  - **当ててから出す**: HPが減ったら8Fで出て、最後に当たってから240F(`kShowFrame`)で12Fかけて消える。暗殺・確殺(`GetIsExecuted`)の敵は出さない。血殺・イベント・トドメ・エンディング中は描かない(撃破の演出も見えない)。
  - 位置: 足元＋`bodyColOffsetY + bodyColHeight` ＋ `kHeadMargin`(5)を画面に直した点の上。形の単位は `kUnit`(1単位=設計解像度1.33px。モックの1単位)。
  - 白い所は22F待って8%ずつ追いつく。当たった瞬間は赤の先と紋が白く光り、5F揺れる。残り30%以下で赤と紋の玉が脈打つ。
  - 撃破(実フレーム44F): 4F 揺れて白く光る(枠を加算で重ねる)→ 斬撃の線が2Fで走って細くなって消える → `SetDrawArea` で上下に分けて、上は左上・下は右下へずれる → 切り口の赤いにじみ・火花14本 → 14Fから消える。撃破の間は位置を止める。
- 画像は `data/UI/EnemyHp/`(`enemyhp_frame.png` 枠・紋・鋲・黒漆の地、`enemyhp_fill.png` 赤の縦グラデ(横に伸ばす)、`enemyhp_gem.png` 紋の赤い玉。乗算済みアルファで読む)。作り直しは `../tools/EnemyHpGen/MakeEnemyHpParts.ps1`。形を変えたら .cpp 先頭の `kFrameOffset〜` などの定数も直す。
- 確認: Release・Debug(x64)でビルドは通った。一時コード(ステージ1でプレイヤーの前に剣兵を出し、HPを台本どおりに減らして撮る)で、出る・減る・脈打つ・撃破の一閃と上下のずれを画面で確認した(一時コードは消した)。そのあと高さを 40→5 に下げたが、下げた後の画面は見ていない。**実際に戦っての確認はまだ**(敵が多いときの重なり、ガンナー・バズーカの高さ、壁の向こうの敵にも出る)。

### 2026-12-11 F2 のデバッグ窓を選べるようにした
- F2 を押すと左上に「Debug Windows」窓が出て、出す窓をチェックで選ぶ(All / None あり)。選んだ物は `imgui.ini` の `[DebugWindows][Visible]` に残る。最初は Enemy Debug だけ。
- 対象: Frame Time / Camera Check / Enemy Debug(ボスだけ。Debug ビルドのみ) / Boss Arm Editor / Stage Lights / Character Look / Sword Look。`imguiApp::IsDebugWindowVisible(DebugWindow::〜)`。
- フォトモードのカメラの窓・ステージ編集の窓は、そのモードの間だけ出る(選択の対象外)。**新しいデバッグ窓を足したら `DebugWindow` と `imguiApp.cpp` の名前の表2つに足す**。
- Debug x64 のビルドと `-bench=120 -stage=3` は通った。画面での確認はまだ。
- (追記)画面の名前を「バトルガイド」から「操作指南」に変えた(ポーズの項目名・画面のタイトル)。クラス名・ファイル名(`BattleGuideScene` / `BattleGuideUI` / `BattleGuide.csv`)はそのまま。

### 2026-12-12 ジャスト回避の青白い残像(PlayerAfterImage)
- モックの N(`../tools/JustDodgeMock/`)をゲームに入れた。ジャスト回避の宙返りの間、今の姿勢を青白く一定の間隔で置き、その場で薄れて消える。
- `Character/Player/PlayerAfterImage.h/.cpp`(vcxproj/filters に登録)。`Player::m_afterImage`。残像は最大12個で、プレイヤーと刀の複製を使い回す(刀は必殺技の刀に持ち替えたら作り直す)。
  - 置くとき: 全部のフレームのワールド行列(`MV1GetFrameLocalWorldMatrix`)を複製に `MV1SetFrameUserLocalWorldMatrix` で写して姿勢を止める。刀は `MV1GetMatrix` を写す。
  - 置くのは `Player::Draw` の中(その時に描く姿勢と同じになる)。ステートは `RequestSpawn()` で頼むだけ。
  - 描くのは本体より先(Zを書かない加算なので本体が上に乗る)。時間は実フレームで進む(`Player::Update`)。
- `PlayerStateJustDodge`: Enter で1つ、そのあと自分の時間で `kAfterImageInterval`(4F)ごと。
- 見た目: `Render/Shader/AfterImagePS.hlsl`(b13。テクスチャの透明は切り抜き、色＝中の明るさ＋ふちの光)。`ModelShaderManager::DrawAfterImage`。複製のマテリアルは全部加算。
- 値は `PlayerAfterImage.cpp` 先頭(残る長さ24F・濃さ0.6・消え方1.3乗・色 0.55,0.75,1.0・ふち 細さ2.0/強さ1.6・中0.3。モックの N の既定値)。
- `PlayerWeapon::GetCurrentModelHandle` を public にした。
- Debug・Release(x64)のビルドは通った。一時コードでステージ1の Idle から前・後ろのジャスト回避に入れて撮った(`../tools/JustDodgeMock/game_ghost_sheet.png`。一時コードは消した)。**実際に敵の攻撃をジャスト回避しての確認はまだ**(色・濃さ、後ろ回避でカメラが追いつかずプレイヤーが画面の外に出る所)。

### 2026-12-12 ステージの読み込みを非同期にした(LoadingScene)
- ローディングの演出(モックの ★ L5＋L4＋L1 に決定)を動かすための土台。**演出はまだ仮**(黒い画面に「Now Loading」と増える「.」、下に赤い進み具合の線)。
- `System::BeginLoadStage(type, isAsync)`: `LoadStage` と同じものを読み始める。モデルは `SetUseASyncLoadFlag(TRUE)` で非同期、エフェクトは `m_pendingEffects` にためるだけ(Effekseer は非同期で読めない)。同じステージなら何もしない。
- `System::UpdateLoadStage(budgetMs)`: 決めた時間の間 `ProcessMessage()` を何回も呼んで非同期を進め、終わったらエフェクトを1つずつ同期で読む。全部終わったら true。`GetLoadStageRate()` は (読み終わった数 ÷ 全部の数)。
- `System::LoadStage` は `BeginLoadStage(type, false)` ＋ 終わるまで `UpdateLoadStage` で、今までと同じく同期(SceneMain::Init・-bench はこちら。読み込み済みなら何もしない)。
- `Scene/LoadingScene`(vcxproj/filters に登録): コンストラクタで `BeginLoadStage`、毎フレーム `UpdateLoadStage(10ms)` して描き、終わったら `ResetScene<SceneMain>`。ステージセレクトとリザルトのリトライはここを通る。ゲームオーバー・トレーニングのやり直しは同じステージなので今まで通り SceneMain へ直接。
- 測った値(Release・起動してすぐ各ステージ): 列車 約0.65秒・ステージ1 約0.76秒・チュートリアル 約1.3秒・トレーニング 約0.52秒(前の同期は約1.0〜1.5秒)。その間も画面は回り、フレームの間隔は最大約33ms(1フレーム飛ぶ程度。エフェクト1つ・大きいモデルの最後の処理の所)。
- Debug・Release(x64)ともビルドは通った。**ステージセレクトから選んで入る確認・演出の作り込み(墨絵・縦書きの名前・心得の帯・円相と朱印)はまだ**。

### 2026-12-12 ローディング画面の演出(LoadingUI、★ L5＋L4＋L1)
- `UI/Menu/LoadingUI.h/.cpp`(vcxproj/filters に登録)。`LoadingScene` が持って、毎フレーム `Update(フレーム, 見せる進み具合, 読み終わってからのフレーム)` → `Draw`。
  - 墨絵: 次のステージの画像を赤黒にした `tone番号.png` を、`reveal番号.png`(墨がにじむ順番。白い所ほど先)を使って `DrawBlendGraph` で出す。**reveal は `LoadBlendGraph` で読むこと**(LoadGraph だと全部出る)。DrawBlendGraph はブレンド画像が border より明るい所を描くので、border を 255 から下げていく。読み終わると16Fで全体へ広がる。その上に全体を少し暗くする黒。
  - 右に縦書きのステージ名(1文字ずつ下りてくる、赤い縁取り)、左に縦の章(`chapterLabel`、トレーニングは「TRAINING」)と赤い線。「ー」は縦の線で描く。
  - 下に心得の帯(`band.png`)＋「心得」＋本文。本文は150Fごとに次へ(最初はランダム)、`{LB}{X}{Y}{RT}{LT}` はボタンの画像。X.png は余白が大きいので2.2倍、Y は `Y_hd.png`。本文の左端は「心得」に重ならないように `kTipMinX` より右。
  - 右下に円相(`enso.png` を `DrawCircleGaugeF` で上から時計回りに描き足す、最大94%)、読み終わると朱印「忍」(`seal.png`)が押される。
- `LoadingScene`: 黒から20Fで出る。見せる進み具合は本当の進み具合を1フレームに最大1/45で追う(読み込みが一瞬でも墨が広がるのを見せる。最短約0.75秒＋終わりの24F)。読み終わって見せる進み具合も1になったら、朱印 → 14Fから10Fで暗くして SceneMain へ。
- 画像は `data/UI/Loading/`。作り直しは `../tools/LoadingGen/MakeLoadingParts.ps1`(`loading_parts.html` を Edge のヘッドレスで撮る。reveal は1枚数秒かかる)。番号は StageType(0〜5)。
- 一時コードで進み具合を遅くしてステージ1・トレーニング・列車・チュートリアルを撮って、墨が順に広がる・名前・心得・円相が出るのを確認した(一時コードは消した)。Debug・Release(x64)ともビルドは通った。**ステージセレクトから実際に入る流れ・朱印が押される瞬間は画面ではまだ見ていない**。
- (追記)墨の背景は暗くて見づらかったので、**P1「写真そのまま・ゆっくり寄る」に変えた**(案は `../tools/LoadingMock/` の第3弾)。
  - `LoadingUI::DrawPhoto`: ステージセレクトと同じ `data/UI/StageSelect/stage番号.jpg` を画面を埋める大きさで元の色(明るさ235)のまま描く(寄る動きは入れたが、ユーザーの希望で外した。止まった写真)。読み終わった瞬間に白を35%から10Fで消す。
  - `DrawShade`: 名前と心得が読めるように、右360pxと下230pxだけ黒のグラデーション(4pxごとの四角)。値は .cpp 先頭の `kPhoto〜` / `kShade〜`。
  - 墨の画像(tone・reveal)は消した。`MakeLoadingParts.ps1` の既定は enso・seal・band だけ。
  - 一時コードで進み具合を遅くしてステージ1・列車を撮って確認した(一時コードは消した)。Debug・Release(x64)ともビルドは通った。白く光る瞬間は画面では見ていない。

### 2026-12-13 Unity のシーンをゲームのデータ(data/Stage)に合わせた
- ゲーム側で直した CSV を優先して、Unity(`ninja_motion`)のシーンを合わせた。ツールは `Assets/Editor/GameDataSync.cs`(`-batchmode -executeMethod GameDataSync.Check` で比べるだけ、`.Apply` で合わせて保存。結果は `Library/GameDataSync.txt`)。前のシーンは `ninja_motion/Backup/before_sync_1213/`。
- 比べる物: 敵(Enemies)・壁ゾーン・フェーズのエリア・明かり(005 ステージ1 / 006 チュートリアル / 007 トレーニング / 004 列車は敵だけ / 003 デモは敵と壁ゾーン)。
- 直した所: ステージ1 = `Run_Corridor1` の Z、`DeathZone__Death_Floor` を足した(箱は壁キックの箱を複製)、エリア `Area_Holo`・`Area_Room`・`Area_Valley` の位置と大きさ。チュートリアル = 敵のフェーズ(+3)、エリア `Area_Kick`・`Area_Run` を足した。列車 = 敵のフェーズとグループ。デモ = 敵(銃兵・バズーカ・ボス)と壁ゾーン `WallRunZone_Street_LeftWall`、目印に付いていた古い敵の点を外した。
- `GateAssetTool` のチュートリアルの扉の開くフェーズを CSV に合わせた(TutRoomExit 2→5、TutShaft 4→7)。ステージ1の扉は同じだった。
- チェックポイント・PhaseFlow は Unity に対応する物が無いので触っていない。Unity で書き出し直してもゲームのデータは変わらない状態(Check で全部「同じ」)。
- (追記)チャプター1(チュートリアル)の最後の長い壁キックの縦穴に、薄い床のような板が浮いていたので消した。縦穴の 6m ごとの明かり(`StageLight`)が明かりの 4m 下に「床の光のたまり(Pool)」を作っていたもの(5枚、y 2〜26m)。
  - シーンから消して書き出し直した(`TutorialStageTool.RemoveShaftPoolsAndExport`。見えない面も調べ直した)。`BuildLongShaft` でも作った直後に Pool を消すようにしたので、作り直しても出ない。明かり・電球はそのまま。
  - 書き出した `TutorialStage.mv1` を縦穴の中から撮って、前の版にあった板が消えたのを確認した。ゲームを動かしての確認はまだ。

### 2026-12-13 コンボトライアル(ポーズから開く・見るだけ)
- スト6のコンボの一覧のように、左にコンボ名とその下のコマンド(ボタンの画像を ▸ でつなぐ)、右にそのコンボの動画をくり返し流す。**成功の判定・ゲーム中の HUD は無い**(最初に作った判定・HUD はユーザーの希望で消した)。
- ポーズの「操作指南」の下に「コンボトライアル」(`PauseScene` の `MenuItem::ComboTrial`)。`Scene/ComboTrialScene` を上に積む。↑↓ で選ぶ、B で戻る。
- コンボの一覧は `ComboTrialScene.cpp` のコンストラクタに直接書いてある(名前・ボタン・動画・説明)。今は 切り上げ1(X Y)/ 切り上げ2(X X Y)/ 切り上げ3(X X X Y)/ 弱4(X×4)/ 強3(Y×3)/ 空中弱5(X Y のあと X×5)/ 切り下し攻撃(A X。空中弱5を単体で出す)/ 空中強(A Y)。8項目が枠に収まるように、`ComboTrialUI` で項目の間隔を詰めている(`MenuUI` の `ItemPitch` / `ItemHeight` を virtual にした)。コマンドのボタンは X・Y・A の画像がある。
- 空中の X は、近くに宙に浮いた敵がいないと空中弱1ではなく空中弱5(急降下)になる(`PlayerStateAttack` の `SearchNearbyAirEnemy`)。なので空中弱5の動画は切り上げ1で打ち上げてから撮り、切り下し攻撃は敵が地上にいるままジャンプして X で撮った。切り上げは上がりきると AirStay に移るので、そこで X を押す。
- `UI/Menu/ComboTrialUI`(`PauseUI` 継承)。項目を2段の高さにするため、`MenuUI` の `DrawItemText` を virtual にして `IsTallItems()`(標準は札があるとき)を足した。
- 動画は `data/Tutorial/combo_rise1〜3.mp4`・`combo_weak4.mp4`・`combo_heavy3.mp4`・`combo_airweak5.mp4`・`combo_downslash.mp4`・`combo_airheavy.mp4`(640x360・30fps・音なし)。トレーニングルームで一時コード(コンボの番号の変化を見ながら `Input::StartRecord` で X・Y を入れ、毎フレーム JPEG で保存 → ffmpeg)で撮った。撮るときだけ敵の欠損を切った(`TrainingManager::Settings::partBreak = 2`)。一時コードは消した。
- Debug・Release(x64)のビルドは通った。一時コードで画面を撮って、一覧・コマンド・動画が出ることは確認した。**ポーズから実際に開いて操作する確認はまだ**。

### 2026-12-13 ポーズから開いた画面を閉じる・戻るときの演出
- 前は、ポーズから開いた画面(カメラ設定・操作指南・コンボトライアル)で B を押すとその場で消え、ポーズのメニューも一瞬で全部出ていた。開くたびに後ろの暗い幕も薄い所から出直していた。
- `PauseUI` に足したもの: `StartClose()` / `IsClosing()` / `IsCloseEnd()`(閉じる演出 8F。パネルが来た方へ引っ込みながら消える。`ApplyOpen` の中で開く演出に重ねる)、`RestartOpen()`(開く演出をやり直す)、`SetShadeFull()`(暗い幕を最初から濃く描く)、`DrawShadeOnly()`。
- 子の画面(`CameraOptionScene` / `BattleGuideScene` / `ComboTrialScene`): コンストラクタで `SetShadeFull(true)`。B(カメラ設定は「戻る」の決定演出の後も)で `StartClose()`、`Update` で閉じ終わったら `PopScene`。
- ポーズ(と操作指南 → チュートリアルから戻ったとき): `NormalUpdate` で `m_isChildOpen` が立っていたら `RestartOpen()`(ポーズは幕も濃いまま)。子が Pop されたフレームの Draw は、まだ `m_isChildOpen` が立っているので、`SceneController::IsTopScene(this)`(足した)で自分が一番上なら幕だけ描く(1フレーム明るくならないように)。
- トレーニングの設定メニュー(`TrainingMenuScene`、ポーズを通らずゲームに戻る)は変えていない。
- 一時コードでトレーニングルームでポーズ → コンボトライアル → B を自動の入力で流して毎フレーム撮り、引っ込んで消える → 幕だけ → ポーズが滑って出る、の流れと背景が明るくならないことを確認した。カメラ設定・操作指南・チュートリアルから戻るところは画面では見ていない。Debug・Release(x64)のビルドは通った。

### 2026-12-13 ポーズ・トレーニングの設定メニューを閉じるときの演出
- 前は B / Start でその場で消えていた。今はパネルが引っ込み、後ろの暗い幕も一緒に消えて(8F)からゲームに戻る。
- `PauseUI::StartClose(bool isShadeOut)`: true なら `DrawShade` の濃さも閉じる演出に合わせて0へ(`m_isShadeOut`)。ポーズから開いた子の画面は今まで通り false(幕は残す)。
- `PauseScene`: B / Start は `m_decideItem = ReturnGame` で `FadeOutUpdate` へ。`FadeOutUpdate` は決定の演出(14F)の後、ステージセレクト以外は `StartClose(true)` → 閉じ終わったら `Decide`。ゲームに戻る音(PauseClose)は閉じ始めに鳴らす(`Decide` からは外した)。フォトモード・ステージ編集も同じく閉じてから。
- `TrainingMenuScene`: 変更なしで閉じる・決定(トレーニング終了以外)は `StartCloseToGame()` → `CloseUpdate` で閉じ終わったら `PopScene`。設定を変えて閉じたとき(暗くして作り直す)は、メニューが引っ込みながら暗くなる(`ResetDraw` で UI も描く)。
- 一時コードでトレーニングルームで Start → B、= → B を自動の入力で流して毎フレーム撮り、どちらもパネルと幕が消えてから戻ることを確認した。設定を変えて閉じる・フォトモードへの決定は画面では見ていない。Debug・Release(x64)のビルドは通った。


### 2026-12-13 ゲームのアイコン(exe)
- タイトルロゴそのまま(案 L1。案は `../tools/IconMock/icon_mock.html`)を `icon.ico`(256・128・64・48・32・24・16px、中身は PNG)にして exe に入れた。作り直しは `../tools/IconMock/MakeIco.ps1`(既定で L1 をここの `icon.ico` に書く)。
- 入れ方は 2025_winter と同じ: `Resource.rc`(`IDI_ICON1 ICON "icon.ico"`)・`resource.h`(`IDI_ICON1` = 101)・`icon.ico` を vcxproj/filters に登録、`Application::Init` の `DxLib_Init` の前で `SetWindowIconID(IDI_ICON1)`。
- Debug・Release(x64)のビルドは通った。exe から取り出したアイコンが元の画像と同じなのは確認した。**起動したときのウィンドウ・タスクバーのアイコンはまだ見ていない**。

### 2026-12-13 フルスクリーン(枠なしのウィンドウをモニターいっぱいに)
- 本物のフルスクリーン(`ChangeWindowMode(FALSE)`)はデバイスの作り直しで画像・MakeScreen・Effekseer が消えるおそれがある(`SetUseGraphBaseDataBackup(FALSE)` なので戻らない)ので使わない。ウィンドウモードのまま枠を消して大きさを変える。描くのはいつも 1280x720 で、DxLib がウィンドウの大きさに引き伸ばす。
- `Application::SetFullScreen(bool)` / `IsFullScreen()`。フルスクリーン: 今の位置を `m_windowPosX/Y` に覚える → `MonitorFromWindow` + `GetMonitorInfo` でウィンドウがいるモニターの範囲 → `SetWindowStyleMode(2)` → `SetWindowSize` → `SetWindowPosition`。戻す: `SetWindowStyleMode(0)` → 1280x720 → 覚えた位置。
  - **`SetWindowSize` はウィンドウをメインのモニターの真ん中に寄せ直す**ので、位置は大きさの後で決める(先に決めると左のモニターでも右のモニターの真ん中に出た)。
- ポーズの3番目に「ウィンドウモード」(`PauseScene::MenuItem::WindowMode`)。A でその場で切り替える(ポーズは閉じない)。今の状態は説明文に出す(名前に入れると枠からはみ出した)。起動はいつもウィンドウで、設定は保存しない。
- 確認: 一時コードで左のモニターに置いて切り替え、ウィンドウが左のモニター(-1920,121 / 1920x1080)とぴったり同じになり、戻すと元の位置・1280x720 になること、フルスクリーンでポーズの項目が枠に収まることを撮って確かめた(一時コードは消した)。Debug・Release のビルドは通った。**ポーズで実際に A を押しての切り替え・ImGui(F2)のマウスの位置・Windows の表示スケールが100%でないPCはまだ見ていない**。

### 2026-12-13 描く解像度を 1920x1080 にした(フルスクリーンでぼやける件)
- 1280x720 で描いて DxLib がモニター(1920x1080)へ 1.5 倍に引き伸ばしていたので、文字のふちがにじんでいた(拡大して確認)。
- `Game::kRenderWidth/kRenderHeight`(1920x1080)を足し、`Application::Init` で `SetGraphMode(1920, 1080)` ＋ `Game::SetScreenSize(1920, 1080)` ＋ `SetWindowSize(1280, 720)`。ウィンドウでは DxLib が 1280x720 に縮めて見せる。**解像度は起動時の1回だけ**(途中で `SetGraphMode` するとデバイスの作り直しになる)。
  - 設計解像度(`kScreenWidth/kScreenHeight` = 1280x720)はそのまま。UI は今まで通り設計の座標で書いて `Game::ScaleX/ScaleY/GetScale` で描く(`GetScale()` が 1.5 になった)。**画面いっぱいに描くときは `Game::GetScreenWidth/Height`、設計の座標なら `kScreenWidth` に `ScaleX` を通す**。
  - 1280 のまま塗っていた3か所(`StageColorGrade`・`SceneMain`・`TrainingMenuScene` の `DrawBox`)を `GetScreenWidth/Height` にした。
  - ImGui: 描く画面とウィンドウの大きさが違うので、`imguiApp::NewFrame` で `io.DisplayFramebufferScale` = 描く画面 ÷ ウィンドウ。ウィンドウでは前と同じ大きさ、フルスクリーンでは等倍(画面に対して小さめ)。マウスはどちらでも合う。
- 確認: 一時コードでタイトル・ステージセレクト・ローディング・リザルト・ゲームオーバー・ステージ1とトレーニングの HUD・ポーズ・カメラ設定・操作指南・コンボトライアル・チュートリアルを、変える前と後で撮って並べた。配置のずれは無し、文字がくっきりした。ウィンドウは 1280x720、フルスクリーンは 1920x1080 になるのも見た。Debug・Release のビルドは通った。
- 必殺技ゲージの輪など、前もって 1280 用に縮めた画像(`tools/HudGen/ShrinkUltParts.ps1`)は 1.5 倍に拡大されるので少し甘い。気になったら縮める倍率を 1.5 倍にして作り直す。戦闘中のエフェクト・血殺・暗殺の UI はまだ見ていない。

### 2026-12-13 ポーズにサウンド設定(BGM・SE の音量)
- ポーズの「カメラ設定」の下に「サウンド設定」。`Scene/SoundOptionScene.h/.cpp`(CameraOptionScene と同じ作り。見た目は TrainingMenuUI)。項目は BGM / SE / 戻る、←→で 0〜10(7 が標準)、すぐ反映。ゲームを閉じるまで覚えておく(保存はしない。カメラ設定と同じ)。
- `SoundManager`: `SetBgmLevel / SetSELevel / GetBgmLevel / GetSELevel`(`kVolumeLevelMax` 10・`kVolumeLevelDefault` 7)。マスター音量 = 今までの初期値 × 段階 ÷ 7(10 で約1.43倍、255 で止める)。前の `SetBgmVolume / SetSEVolume / GetBgmVolume / GetSEVolume` は消した(どこからも使われていなかった)。
- **SE の音量を鳴らすときに計算するようにした**: 前は Init で「マスター音量 × 倍率」を `m_seVolumes` に入れていたので、マスター音量を変えても SE は変わらなかった。今は `m_seRates`(倍率)を持ち、`CalcSeVolume` で計算(PlaySE / PlaySELoop / FadeOutSE)。鳴っている SE(足音のループなど)も段階を変えた瞬間に直す。
- SE を変えると `ValueChange` が新しい大きさで鳴る(先に段階を変えてから `StartValueChange`)。
- Debug・Release のビルドは通った。Release を起動して落ちないことだけ確かめた。**ポーズで実際に開いて音量を変える確認はまだ**。
- (追記)サウンド設定のバーを長くした: TrainingMenuUI のバーは値の枠(`SetValueSlot`)の幅で描くので、`SoundOptionScene` の枠を全角の空白6個分(`kBarSlot`)にした。これ以上広げると「＜」が「BGM」にかかる。説明は「〜。7 が標準。」だけにした(「0 で消える」を入れると「。」だけが次の行に落ちた)。
- (追記)**ポーズの「ウィンドウモード」を「ウィンドウ」にして、←→ で フル / 1280 を選ぶ形にした**(A での切り替えはやめた。A では何もしない)。押した瞬間だけ切り替えて `ValueChange` を鳴らす。
  - `PauseUI::SetItemValues(項目ごとの文字)` / `StartItemValueChange(dir)`: 項目の右に値を出し、選んでいる間は＜＞(TrainingMenuUI と同じ見た目・揺れ・入る動き)。空の項目は出さない。`DrawListPanel` の後に `DrawItemValues`。
  - 項目名が長いと値と重なるので、名前は「ウィンドウ」、値は「1280」(「ウィンドウサイズ」＋「1280×720」は重なった)。
- 一時コードでポーズ(ウィンドウを選んだところ)とサウンド設定を撮って、重なりが無いのを確かめた(一時コードは消した)。Debug・Release のビルドは通った。**実際に ←→ でフルスクリーンに切り替える操作はまだ試していない**(切り替えの処理は前の `Application::SetFullScreen` のまま)。

### 2026-12-15 Kingmech の登場演出(目が光る → 起き上がる → 吠える)
- 流れ(実フレーム、約6.5秒): 0 うずくまる(`Idle1_Toilet`、ブレンドなし)・ステージの曲を消す・目のアップのカメラ → 40 目が光る(`EyeGlow` を両目に・小さく揺れる・仮の SE `FinisherCharge`) → 70 起き上がる(`TransitionIdle1ToIdle3`)・見上げるカメラへカット → 130 吠える(`Roar`)・ボスの曲・大きく揺れる → 195 目を消して `EnemyIdle`・`PlayerCamera` に戻す。値は `KingmechAppear.cpp` 先頭。
- `Character/Enemy/Kingmech/State/KingmechAppear.h/.cpp`(ボスのステート、vcxproj/filters に登録)。演出中は `SetIsEventPlaying(true)`(入力・HUD・ボスのHPバーを止める)。目のエフェクトは head の骨から見た位置(-16.4, -21, ±9)に毎フレーム動かす(`SetPosPlayingEffekseer3DEffect`)。途中で抜けても Exit で目を止めてイベントを戻す。
- **カメラは1クラス1カット**(今のカメラの作りに合わせた。切り替えはボスのステートがカットでする):
  - `BossAppearCamera`(Type 6、前からあった空のクラスを作り直した): うずくまったボスの目のアップ。ボスの足元から 前330〜380(少しずつ寄る)・高さ105、注視点は前60・横45・高さ100、画角40°、ニア10。
  - `BossAppearRiseCamera`(Type 34、新規): 前900・横250・高さ60 から見上げる。注視点の高さは起き上がりに合わせて 80→260、画角55°。
  - 「前」は Enter のときのボス→プレイヤーの向き。どちらも Exit でニアを100に戻して角度を計算し直す。
  - 注視点を head の骨から取る形も試したが、目が画面の下にずれた(取る時の姿勢がずれているらしい)ので、足元からの決まった位置にした。
- `EnemyBase::StartAppearMovie()` / `IsAppearMoviePlaying()`(仮想、標準は false)。Kingmech が上書き。
- `PhaseManager`: `BossAppear` のイベントで、出したボス(`IsBoss`・生きている)の `StartAppearMovie` が true なら、演出が終わるまでフェーズを進めず、終わってから `ApplyBossSettings`(視野角・攻撃の上昇。曲は吠えた所で流しているので何もしない)。登場演出の無いボスは今まで通り。リスポーン(`StartFromPhase`)では演出しない。
- 目のエフェクト `data/Effect/Kingmech/EyeGlow.efk`(1/20、20倍で再生。元データは `../EffectTools/BossAppear/BossEyeGlow.efkefc`。**光のノードは寿命が無限なのでゲームで止める**)。`AsyncData::KingmechEyeGlowEffect`、Kingmech と一緒に読む。目の位置は `../tools/BossAppear/headshot`(顔のアップを撮って骨と目の位置を描く)で決めた。
- 確認: Debug・Release(x64)のビルドは通った。一時コードでステージ1のボスの手前へ飛んでエリアに入り、演出の流れ(目のアップ → 目が光る → 見上げて起き上がる → 吠える → 通常のカメラで戦闘開始)を画面で確認した(一時コードは消した)。**音は聞いていない**(SE は仮)。実際に歩いてエリアに入る確認・カメラが壁に埋まらないか(ステージとの当たり判定はしない)はまだ。
- (追記)目の光を黄色にした(Glow 255,200,30 / Core 255,250,200 / Bloom 255,180,20 / Flare 255,225,80。`EyeGlow.efk` を書き出し直した)。大きさはゲームの倍率で上げた(`kEyeEffectScale` 20→30)。
- (追記)最後に戦闘のカメラへ戻るのをゆっくりにした: `BossAppearRiseCamera::GetOverrideBlendSetting`(Lerp・70F・EaseInOut 2.0、視野角も同じ)。前は PlayerFollowCamera の標準(20F)だった。
  - **上書きのブレンドで入ると PlayerFollowCamera は前のカメラの角度を受け取らない**(後ろを向いて終わった)ので、`KingmechAppear::Finish` で PlayerFollowCamera を自分で作り、`SetCameraAngle`(プレイヤー→ボスの向き、縦 π/10)してから `ChangeState` する。
  - 一時コードで撮って、プレイヤーの後ろからボスを見る形へゆっくり引くのを確認した(一時コードは消した)。
- (追記)起き上がり(`TransitionIdle1ToIdle3`、60F)を **0.4倍**にした(アニメCSV の3列目)。150F かかるので、吠える 130→220・戦闘開始 195→285、見上げるカメラの注視点を上げる長さ `kTiltFrame` 60→150。演出は全部で約4.8秒。一時コードで撮って、起き上がりきってから吠えるのを確認した。**アニメの速さを変えたら、この3つも合わせること**。
- (追記)**吠える演出を作り直した**(光の輪・筋の Effekseer は「全然違う」と言われたので消した。`BossRoar.efk` / `RoarStreak.png` / `AsyncData::KingmechRoarEffect` は無い)。
  - **画面効果 `UI/Effect/RoarFxUI`**(`Render/Shader/RoarFxPS.hlsl`、定数は b11。**b14 以上はコンパイルできない**(スロットは0〜13))。`BattleManager::RequestRoarFx(頭の位置)` で始まる。`UIManager::InGameInit` で LookNextFxUI の次に登録。
    頭(画面の位置に毎フレーム直す)から 空気の波4つ(9Fおき、画面がゆがむ)＋外へ引っ張られる放射ブラー(吠えた瞬間が強く、8Fで3割に引く・震える)＋色ずれ＋ふちを暗く。全体 70F(最後の20Fで弱める)。値は .cpp 先頭。
  - 吠えた瞬間にカメラの揺れを強く(12・60F)し、FOVパンチ +8°(30F)。
- (追記)**土煙 `data/Effect/Kingmech/BossDust.efk`**(1/20。元データ `../EffectTools/BossAppear/BossDust.efkefc`)。`AsyncData::KingmechDustEffect`。
  - 中身: RingDir/Puff(地面を外へ広がる煙の輪 36個)・CenterSmoke(足元から立ちのぼる煙)・Debris(飛び散って落ちる破片 `GP_Debris`)。色は茶色っぽい灰色。
  - 起き上がり始め(kRiseFrame)に足元へ 20倍、吠えた瞬間に 14倍。
- 一時コードで撮って確認した(起き上がりで足元が煙に包まれる・吠えた瞬間に画面が外へ引っ張られて波打つ)。最初の放射ブラー 0.11 はボスが見えなくなったので 0.06＋瞬間だけ強くした。

### 2026-12-16 ロックオンカメラにスプリングアーム
- `LockOnCameraState::FixCameraPos`: 今まで計算していた「敵の反対側から30°ずらした角度」は `m_goalAngleH`(目標)に入れ、`m_angleH`(今)を毎フレーム動かしてから位置を作る。
  1. `DragCameraByPlayerMove`: PlayerFollowCamera と同じ引きずり(注視位置 `GetCameraFocusPos` の水平の移動量。前フレームは `m_prevFocusPos`、`Enter` で初期化)
  2. `ChaseGoalAngle`: 目標との差を -180〜180° にそろえて `kAngleChaseRate` だけ寄せる
  3. 位置は `m_angleH` から(`(-sin, 0, -cos) × kToPlayerLength` ＋ 高さ `kCameraPosOffsetY` ＋ 注視位置)。前は目標の向き(`RotPtoC`)のままで張り付いていた
- 定数は .cpp 先頭: `kDragRate` 0.4 / `kAngleChaseRate` 0.08 / `kDragMaxMove` 200。
- プレイヤーの移動の向き(`PlayerState.cpp` の `GetCameraAngleH`)は今の `m_angleH` のままでよい(画面の向きと合う)。
- 対象を切り替えたときの位置の lerp(30F)は残してある。
- Debug・Release(x64)ともビルドは通った。**ゲームでの確認はまだ**(遅れ具合・切り返したときの回り方)。

### 2026-12-16 攻撃・被弾のボイス
- 音: `data/Sound/SE/Voice/Attack0.wav`(audiostock 1047715「ふっ」)・`Attack1.wav`(788191「はっ」)・`Damage.wav`(1047735「ううぅっ」)。ダウンロードの mp3 を ffmpeg で 44.1kHz モノラル・前後の無音を切る・ピーク -1dB にした。
- `SoundManager::PlayAttackVoice()`: 振りの SE を鳴らした所(`PlayerStateAttackBase::UpdateSwingSe`。コンボ・溜め攻撃)で呼ぶ。`m_voiceCoolFrame` が0なら `kAttackVoiceRate`(40%)で2つからランダムに鳴らす。ボイス(攻撃・被弾・暗殺/確殺)を鳴らすと `kVoiceCoolFrame`(27F)にし、`SoundManager::Update` で毎フレーム1ずつ減らす(実フレーム)。値は SoundManager.cpp 先頭。
- `PlayDamageVoice()`: `Player::OnDamage` で HP を減らした直後(無敵時間中は鳴らない)。
- Debug(x64)でビルドは通った。**ゲームで聞く確認はまだ**(確率・間隔・音量)。
- (追記)攻撃・被弾のボイスを大きくした: wav を +6dB してリミッターで頭を -1dB に抑えた(平均で +2〜4.6dB)、音量の倍率を `kAttackVoiceVolumeRate`(2.0。ほかのボイスは 1.5)。
- (追記)**ボイスの音量**: `SoundManager::SetVoiceLevel / GetVoiceLevel`(段階は BGM・SE と同じ 0〜10、7 が標準)。名前が `Voice` で始まる音(プレイヤーのボイス・ウミの無線)は SE ではなくボイスのマスター音量を使う(`CalcSeVolume`)。敵のボイス(ZakoVoice・BossHadouVoice など)は SE のまま。
  サウンド設定(`SoundOptionScene`)に「ボイス」の行を足した。値を変えると `VoiceAttack0` を鳴らす。音量の段階は保存していない(BGM・SE と同じ)。画面での確認はまだ。
- (追記)**チャプター0(列車、`StageType::Train`)の始まりに「任務を開始する」**: `data/Sound/SE/Voice/MissionStart.wav`(ダウンロードのアンジーさんの wav をそのまま)、`VoiceMissionStart`。列車は登場演出が無いので、`SceneMain::Init` で `m_startVoiceFrame` = `kStartVoiceFrame`(50F。フェードイン30F＋間)にして、`NormalUpdate` で0になったら鳴らす。リスポーンでは鳴らさない。ゲームで聞く確認はまだ。

### 2026-12-16 ボス Kingmech の SE(つなぎだけ。音はまだ)
- 候補の試聴ページ: `../tools/AudiostockSearch/boss_se.html`(13場面。タイトルで選んだだけで耳では選んでいない)。
- `SoundManager` で `data/Sound/SE/Boss/〜.wav` を読む(`bossSes`、倍率 `kBossSEVolumeRate`)。**ファイルが無ければ鳴らないだけ**なので、選んだ音をこの名前で置けば鳴る。
  | 名前 | 鳴らす所 |
  |---|---|
  | BossBoot | `KingmechAppear` 目が光る(無ければ今まで通り仮の FinisherCharge) |
  | BossRoar | `KingmechAppear` 吠える／技6(攻撃CSV) |
  | BossSwing / BossStomp / BossPunch / BossDashHit | 技0・2・3・4(攻撃CSV の seName / seFrame) |
  | BossDash | 技4 の走り出し(土煙と同じ所) |
  | BossMissileLaunch | `KingmechMissileTurn` 1発撃つたび |
  | BossMissileWarn / BossMissileFall / BossExplode | `KingmechMissile` 予告の円・落ち始め・着弾 |
  | BossGatlingExplode | `KingmechGatlingWeapon` 投げ返したガトリングの爆発 |
  | BossGatlingSupply | `KingmechGatling::FinishSupply` |
  | BossMetalHit | `BossEnemyKingmech::OnDamage`(当たるたび) |
- **敵の攻撃CSV の SE を鳴らすようにした**: `EnemyAttack::Update` で攻撃のアニメが `seFrame` を過ぎたら `seName` を1回鳴らす(全部の敵)。列は前は「進行度」(`seFrameRate`)だったが、どこも使っていなかったので**フレーム**(`seFrame`)に変えた(6つの攻撃CSVの説明の行も直した)。Kingmech 以外の CSV は空のまま。
  Kingmech の値: 0 横なぎ 44F・2 踏みつけ 28F・3 地面パンチ 29F・4 ダッシュ 22F(エフェクト・判定の始まりに合わせた)、6 Roar は 30F(判定 37F の少し前。見て直す)。
- 足音(候補③)はまだつないでいない(歩きのアニメの足が着くフレームが要る)。
- Debug(x64)でビルドは通った。
- (追記)**12本を入れた**(`../tools/SePrep/PrepBossSe.sh` で無音を切ってピーク -1dB。落とした `audiostock_番号.mp3` から作り直せる)。
  BossBoot 1398811 / BossRoar 1094381 / BossStep 115442(まだ鳴らしていない) / BossSwing 1644087 / BossStomp 1298585(2.8秒で切る) / BossPunch 1476027 / BossDash 322221 / BossMissileLaunch 955311 / BossMissileWarn 119884 / BossMissileFall 42262 / BossExplode 60305 / BossGatlingSupply 60620。
  BossGatlingExplode 1212731(投げ返したガトリングの爆発、約3.3秒)も入れた。**まだ無い**: BossDashHit(ダッシュでぶつかる)。
- (追記)ボスを斬った金属の音(BossMetalHit)は**ユーザーの判断でやめた**(読み込み・呼び出しとも消した)。
- 音量はどれも倍率1.0。ゲームでの聞こえ方はまだ確かめていない。
- (追記)壁走りから離れるとき(`PlayerStateWallRunKick::Enter`、A で蹴る・壁が切れる)にも `WallKick` の音を鳴らす。
- (追記)「ぜんぶ　きる」(`VoiceUltStart`)は必殺技の発動(1回目の LT)ではなく、**真血殺(2回目の LT、`PlayerStateUlt::Enter`)で溜めの音と同時に鳴らす**ようにした。発動のときはボイス無し。
- (追記)Kingmech のトドメ(`KingmechFinisher`)でも、構え(Stance)に入ったとき溜めの音と同時に「ぜんぶ　きる」(`VoiceUltStart`)を鳴らす。
- (追記)Kingmech が少し浮いて見えるので、見た目だけ20下げた(`BossEnemyKingmech.cpp` 先頭の `kModelOffsetY`)。`CharacterBase::m_modelOffsetY`(標準0)を `UpdateAngleAndPos` の位置に足す。足元の位置・当たり判定・影は変わらない。

### 2026-12-17 左下のUIに回復(RB)を足した
- `SkillButtonUI`(左下の十字)の右上に RB の菱形の板。LB の板と左右対称(真ん中から右上へ `kLbPlateOffset`)で、大きさ・板の色も同じ。右に「癒」の字。
- HPが減っている(HP>0 かつ満タンでない)と縁が翡翠(`kHealColor` 120,230,170)になり、後ろの光がゆっくり脈打つ。満タンのときは RB と字を薄く(`kHealOffAlpha`)、縁はふだんの色。
- RB を押して HP が増えたフレームに光が広がる(`m_healFlash`、スキルがたまった光と同じ長さ)。押した瞬間の板の光・RB が跳ねる動きは、使えるときだけ。
- 回数は今も無制限なので、個数は出していない(アイテムの個数を作るときに板の横に数を足す)。
- Debug(x64)でビルドは通った。**画面での確認はまだ**(`-bench` の引数が今の Application.cpp に無く、ステージに入って撮れなかった)。
### 2026-12-17 回復は3つまで・チェックポイントでスキルゲージと回復を増やす
- `Player::m_healCount`(最初は3、上限 `kMaxHealCount` 3)。RB の回復で1つ減り、0なら使えない。`GetHealCount / GetMaxHealCount / AddHealCount`。
- `Player::OnCheckpointActivated()`: スキルゲージを最大の50%(`kCheckpointSkillRate`)増やし、回復を2つ(`kCheckpointHealCount`)増やす(3で止まる)。値は `Player.cpp` 先頭。
  `CheckpointManager::Activate` で演出ありのとき(プレイ中に触れたとき)だけ呼ぶ。始まったときの起動済み・飛ばした分では増えない。
- 左下の RB の板: 「癒」の下に残りを菱形3つで出す(ある=翡翠・無い=暗い灰)。増えた瞬間はある分が光る。残りが0なら HP が減っていても板は薄いまま。
- Debug(x64)でビルドは通った。**ゲームでの確認はまだ**(倒れてやり直したときに回復の数を戻すかは決めていない。今はプレイヤーを作り直すときに3に戻る)。
### 2026-12-20 登場演出中もポーズを開ける・着地の写真
- 登場演出(ステージ1・チュートリアル)の間だけ、Start でポーズを開ける(`SceneMain::m_isStartMovie`)。演出中は入力を止めているので、`Input::IsRealTriggered("Start")` で見て、`Input::ReleaseInputBlock()` で受け付けに戻してからポーズを積む。フォトモード・ステージ編集の間も入力を止めない。ほかの演出(Kingmech の登場・トドメ・エンディング)は今まで通り開けない。
- ポーズを開くとカメラの `Exit()` が呼ばれて状態が変わるので、`PlayerStartMovieCutCamera` はニアを、`PlayerStartMovieTurnCamera` は回り込みの角度を毎フレーム入れ直す。演出中のポーズ・フォトモードはニアを 10 にして(`kMoviePauseNear`)、戻ったら 100 に戻す。
- 確認: ソースのコピーに一時コードを入れてステージ1で、屋上・着地直後(フォトモードも)・回り込み中にポーズして、戻って最後まで進むのを撮って見た。チュートリアルの演出中のポーズと、実際のコントローラーでの操作はまだ。風の音(`FallWind`)はポーズ中も鳴ったまま。
- 着地の写真: `../進捗/img/StartLand_*.png`(`cool1〜4` は写真用に置いたカメラ)。
- 見つけた問題(直していない): チュートリアルの C5(着地を見上げるカット)はコンテナがカメラの前をふさいで、着地の約7F後まで見えない。

### 2026-12-21 ローディングは読み終わったら A で進む
- `LoadingScene`: 読み終わって朱印が出たら `WaitInputUpdate` で A を待つ(読み終わってから `kInputWaitFrame` 14F は受け付けない)。A を押したら `kExitFrame` 10F で暗くして `SceneMain` へ。Input の Update はこのシーンで毎フレーム呼ぶ。入るときに `SetInputBlocked(false)`。
- `LoadingUI::Update` に `isWaitInput` を足し、読み終わったら円相の中に A ボタンの画像を出してゆっくり明滅させる(`DrawPrompt`、値は .cpp 先頭の `kPrompt〜`)。朱印(「忍」の seal.png)は変だと言われたので描くのをやめた(画像は `data/UI/Loading/seal.png` に残っている)。
- Debug・Release(x64)のビルドは通った。**ゲームでの確認はまだ**(文字の位置・大きさ、A を押してからの暗転)。
### 2026-12-22 刀の柄頭に房飾り(HPのUIの房を3Dに)
- モデル: `../tools/SwordCharm/make_charm.py`(Blender のスクリプト。`blender -b --python make_charm.py -- 出力フォルダ [render]`)。HUD の房と同じ形・色: 銀の輪 → 赤と薄赤の2本をねじった組紐 → 菊結び(5つの輪＋銀の玉) → 銀の房頭 → 赤い糸44本。全長は刀の単位で約35(柄とほぼ同じ)、約6000三角形。
  - `SwordCharm.x` を書き出し、`../tools/FbxToMv1/convert.exe flat` で `data/Player_Weapon/SwordCharm.mv1`(flat でないと暗くて黒く見えた)。フレームは `CharmCord`(輪と上の紐、原点が付ける点)の子に `CharmTassel`(結び目から下、支点 y=-11.6)。
- ゲーム: `AsyncData::PlayerCharmModel` で読む。`PlayerWeapon::DrawCharm` で柄頭(刀の先と反対の端。`CalcPommelLocal`、katana_blend は y=-23.2)に付け、2つの点(紐の下の端・房の先)を重力と減衰で動かす振り子にする。紐の向きにモデルを倒し、`CharmTassel` を `MV1SetFrameUserLocalMatrix` で房の向きへ。Update は1フレームに2回呼ばれることがあるので、揺れは Draw で1回だけ進める。値は .cpp 先頭の `kCharm〜`(重力 0.3・減衰 0.9)。
- 確認用ツール `../tools/SwordCharm/charmshot.exe`(同じ揺れの計算でアニメを流して撮る)。画像は `../tools/SwordCharm/out/game_sheet.png`(立つ・走る・攻撃)。走ると柄頭の上まで跳ね上がることがある。柄や手を通り抜けることがある(当たりは無し)。
- Debug・Release(x64)のビルドは通った。**ゲームの中での確認はまだ**(必殺技の長い刀に付いたとき。スロー中の揺れは 12/26 に直した)。

### 2026-12-22 操作UI(左下の十字)の X・Y のガビりを直した
- 原因: `SkillButtonUI` の X・Y は 64px の `X.png`・`Y.png`(丸は直径約25px)を約1.5倍に**拡大**して描いていた(A・B は 128px を縮めて描くのできれい)。
- `data/UI/button/X_hd.png` を作った(`../tools/ButtonIconGen/MakeButtonX.ps1`。A.png を時計回りに90度回して赤い側を左にし、字を X に描き替え。Y_hd.png の作り方と同じ)。
- `SkillButtonUI` は `X_hd.png`・`Y_hd.png` を使う。`kXYScale` = 37.5/96、`kBadgeScale` = 28/96(画面での大きさは前と同じ)。
- ほかの所(ComboTrialUI・TutorialUI・LoadingUI・ResultUI・暗殺/確殺UI)は今も 64px の X.png・Y.png のまま。
- Debug(x64)のビルドは通った。Release はゲームが起動中で exe を上書きできず未ビルド。**ゲームの中での見た目はまだ見ていない**(同じ大きさ・バイリニアで縮めた画像を並べて比べただけ)。

### 2026-12-22 空中に出た巡回・見張りの敵が気づかないまま戦い出す件
- 原因: 巡回・見張りの配置は `m_isPlayerFound` を false にするが、空中に出ると `EnemyAirFall` に入り、着地で `NextAfterRecover`(Idle)へ進んで戦い出す。発見のフラグは false のままなので着地した瞬間から暗殺できた(`m_isPlayerFound` の初期値は true で、Idle の配置は関係ない)。
- `EnemyAirFall::Update` の着地で、気づいていなければ true にして `NextOnPlayerFound`(初期は Chase)へ。巡回中に段差から落ちた敵も着地で気づく。
- Debug・Release(x64)のビルドは通った。**ゲームでの確認はまだ**。

### 2026-12-22 確殺のカメラを近くした
- NG4 の録画 `画面録画 2026-11-11 210744.mp4`(近距離=1.0〜3.0秒の突き刺し、遠距離=6.0〜9.2秒の斬り抜け)の構図に寄せた。演出の時間は変えていない。
- 近距離(Short) `PartBrokenShortCamera`: 水平距離 350→170、高さ 300→220、注視点 腰+50→+10(近づけただけだと2人が画面の下に寄ったため)。その前の `PartBrokenShortCameraStart` は 350→260。
- 遠距離(Long) `PartBrokenLongCamera`: 距離 350→200(始まり)、200→150(終わり)。最初の `PartBrokenLongCameraStart`(300)は変えていない。原作の「首が飛ぶ瞬間に引く」動きは入れていない。
- 確認: 作業用のコピーに一時コードを入れ、トレーニングルームの剣兵で A・B を撮って原作と見比べた。Debug・Release(x64)のビルドは通った。**実際の操作・壁ぎわ・ほかの敵での確認はまだ**。

### 2026-12-22 敵の性格(EnemyPersonality.csv)
- `data/Enemy/CSV/EnemyPersonality.csv`(列 name, ai, guardRate, forceHitCount, parryGauge, partBreakRate)。`EnemyStatus.csv` の値に上書きする。空欄は元のまま。敵配置CSVの最後の列 `personality` に name を書く(空・列なしなら今まで通り)。
  - `NoGuard`: ガードしない・部位破壊しない / `EasyBreak`: ガードしない・被部位破壊率3(弱攻撃4段でほぼ必ず腕が落ちる) / `GuardOnly`: 動かずガードし続ける(溜め攻撃などで割れる。起き上がったらまたガード)。
- 流れ: `DataManager::LoadEnemySpawnData` → `EnemySpawnData::personalityName` → `EnemyManager::CreateEnemy` の `SetPersonality` → `EnemyBase::ApplyPersonality`。`InitializeStatus` の最後でも呼ぶので、F8 の読み込み直しでも残る(F8 は EnemyPersonality.csv も読み直す)。name の書き間違いは Debug で assert。
- ガードのみは `m_aiType`(`EnemyAiType::Guard`)。`NextAfterIdle`・`NextOnPlayerFound`・`NextAfterRecover`・`NextAfterParry` が `EnemyGuard` を返し、`EnemyGuard::Update` で毎フレームプレイヤーの方を向く。Kingmech は `NextAfterIdle` を自分で持っているので、使うならそちらにも足す。
- 列を足すときは `EnemyPersonalityType` と `ApplyPersonality`。`Split` は行末の空欄を列ごと消すので、値ごとに列数を確かめている。
- チャプター0(`Enemies004.csv`)の割り当て: フェーズ1・2 = NoGuard、3 = EasyBreak、4 = GuardOnly(2体とも)、5・6 = 空欄。
- Unity(`ninja_motion`)の `EnemySpawnPoint` に `personality`、`EnemySpawnExporter` の書き出し・読み込みに列を足した。**TrainStageScene の敵にはまだ値が入っていない。書き出す前に Tools > Enemy Spawn > Import CSV で `Enemies004.csv` を読み込む**(そのまま書き出すと性格が消える)。
- 確認: 作業用のコピーで測った。ガードした割合(弱攻撃1000回) NoGuard 0・EasyBreak 0・空欄 198・GuardOnly 1000、部位破壊(破壊率19%の攻撃1000回) 0・602・164・173。GuardOnly は気づいてからずっとガード → 溜め攻撃で GuardBreak → 約200F後にまたガード。Debug・Release(x64)のビルドは通った。**チャプター0を通して遊んでの確認はまだ**。

### 2026-12-24 スキル・必殺技はチュートリアルを開くまで使えない
- 決め方: フェーズの遷移表(`PhaseStage004.csv`)の Tutorial の行から毎フレーム計算する。`PhaseManager::IsTutorialLocked(id)` は、その行の to のフェーズより前か、入ってからチュートリアルが開くまで true。表に行が無いステージ(チャプター0以外)はいつも false。見たかどうかのフラグは持たないので、途中のフェーズから再開しても正しい。
- `SceneMain::UpdateSkillLock()`(Init の UI を作る前と、毎フレーム `m_player->Update` の前)が `Player::SetSkillLocked / SetUltLocked` に渡す。使えなくする所は `CanSkillAttack`(ブザーも鳴らない)と `CanUltAttack` の先頭だけ。
- ロック中の見た目: スキル・必殺技のゲージは空(枠と「殺」の紋章は残る)、左下の十字の LB の板とスキルのアイコンは出さない。本当のゲージは満タンのままなので、使えるようになるとたまる動きと満タンの音が出てすぐ使える。
- ロック中の LB+X / LB+Y は普通の弱・強攻撃になる(ゲージ不足のときと同じ)。
- チュートリアルの出る順番を変えるときは遷移表だけ直せばよい。id の `Skill` / `Ult` を変えたら `UpdateSkillLock` も直す。
- 確認: Debug・Release(x64)のビルドは通った。作業用のコピーに一時コードを入れ、チャプター0のフェーズ1〜6で LB+X・LB+Y・LT を入れて、スキルはフェーズ4・必殺技はフェーズ5のチュートリアルが開いてから出ること、フェーズ4・5からの再開、ステージ1の始まりで最初から使えることを確かめた。**コントローラーで通して遊んでの確認はまだ**(チュートリアルを閉じた直後のゲージの動きと音)。

### 2026-12-24 スキル・必殺技のゲージは、チュートリアルを閉じた後に出現する
- 上の「空に見せる」をやめ、使えない間はゲージごと描かない。モック(`../tools/HudAppearMock/`)の **S1 枠が伸びる・U1 紋章がはまる** に決定。
- `PlayerHUD` の `m_skillAppearFrame` / `m_ultAppearFrame`(0=まだ出ていない)だけで見た目が決まる。`UpdateAppear()` がロック中は0、外れたらHUDが見えている間だけ+1。最初から使えるとき(再開・ほかのステージ)は `Init` で最後の値にするので動きは出ない。必殺技は途中で発動したら最後まで飛ばす。出現中でもスキル・必殺技は使える。
- スキル: 0〜16F 枠が左から伸びる → 13〜20F 目釘がはまる → 20F〜 たまる(前からあるたまる動き・光・音)。`DrawSkillFrame()`。
- 必殺技: 0〜11F 「殺」が2倍から縮む(この間は紋章だけ) → 11F〜 白い光と波紋、輪が出る → 20F〜 たまる(満タンの音はここ) → 45F〜 満タンの光と波紋。`DrawUltAppear()`。
- LB の板は `SkillButtonUI` の `m_appearFrame` で別に数える(16F で出て50F まで光る)。**`kLbAppearStart` / `kSkillFillStart` は PlayerHUD.cpp の `kSkillFrameInEnd` / `kSkillFillStart` と合わせる**。
- `hud_frame.png` からスキルの枠と目釘を分けた(`hud_skillframe.png`・`hud_skillpin.png`。`tools/HudGen/MakeHudParts.ps1 -Parts skillframe` / `skillpin`)。
- 確認: Debug・Release(x64)のビルドは通った。作業用コピーの一時コードで列車のフェーズ4・5の出現をコマ撮りし、途中で必殺技を発動したとき・フェーズ5からの再開(動きが出ない)も見た。**チュートリアルの画面を実際に開いて閉じる流れと、音の確認はまだ**。

### 2026-12-24 列車(チャプター0)のスロープと4両目の屋根を半分の高さにした
- 屋根・踊り場 y=602 → **301**。スロープの長さ(16m)は同じなので、ゆるやかになった。前のログの「屋根y=602 / 6.02」は古い値。
- 一緒に下げた物: 4両目の車両(デッキより上の高さを半分に縮めた)・手すり・渡り板・屋根の剣兵2体(`Enemies004.csv`)・復活地点 `CP_Car4`・`TrainLighting` の4両目の車内の範囲(`kCarRanges` に天井の高さの列を足した。直さないと屋根の上が車内の光になる)。
- Unity(`ninja_motion`): `TrainStageScene` に適用して保存済み。ツールは `Assets/Editor/TrainLowRoof.cs`(**適用済みなので ApplyAndExport は呼ばない**)、直したメッシュは `Assets/TrainStage/LowRoof/`。前のシーンは `Backup/TrainStageScene_before_lowroof_1224.unity`。
- シーンの敵に性格(personality)が入っておらず、書き出すと CSV の NoGuard / EasyBreak / GuardOnly が消えた。シーンにも入れたので、今は書き出しても消えない。
- 復活地点は Unity に無く CSV だけ。`build_train_stage.py`(Blender)は前の高さのまま。
- 確認: Debug・Release のビルド、当たり判定の高さ、作業用コピーで自動で歩かせて上り・下りとも床から離れないこと、敵が屋根に立つことを見た。**戦っての確認はまだ**。

### 2026-12-25 ダッシュからジャンプ・壁走りして着地したらダッシュを続ける
- `Player::m_isDashing`。`Player::ChangeState` だけで管理する: FastRun で true、Jump / Fall / WallRun / WallRunKick ではそのまま、それ以外(攻撃・回避・被弾・Idle・Move・WallStay・WallKick など)で false。
- `PlayerStateFall` の着地で、スティック入力があり `m_isDashing` なら FastRun へ。`m_moveVel` は Jump などで0になるので、移る前に `m_targetVec * kRunSpeed` を入れる(入れないと0から加速し直す)。
- 着地のたびに `DashStartEffect` が出る(FastRun の Enter)。

### 2026-12-26 房飾りの揺れをタイムスケールに合わせた
- 揺れの計算を `PlayerWeapon::DrawCharm` から `UpdateCharm(timeScale)` に分けた。`Player::ApplyPos` の最後(押し戻しの後)で1フレームに1回だけ呼ぶ(`Update` は1フレームに2回呼ばれるので入れない)。`DrawCharm` は描くだけ。
- 渡すのは `m_trailTimeScale`(全体 × プレイヤーのタイムスケール。刀の軌跡と同じ)。スロー・ヒットストップではその分ゆっくり揺れ、更新が止まるポーズ・フォトモードでは止まる。
- 前の位置との差で速さを出すのをやめて、速度(`m_charmMidVel / m_charmTipVel`)を持つ。上限は `kCharmMaxSpeed`(60)。
- 確認: Debug・Release(x64)のビルド。計算だけを取り出して前と比べ、等速では同じ動き・0倍では止まる・0.5/0.2/0.1倍では1フレームの動きが小さくなることを見た。**ゲームの画面での確認はまだ**。`../tools/SwordCharm/charmshot.exe` は前の計算のまま(等速なら同じ)。

### 2026-12-29 中ボス用のモデル ButcherDemon.mv1 を作った
- 元は Unity Asset Store の「3D Butcher Demon Character」(Garshasp・無料)。`data/Enemy/ButcherDemon/ButcherDemon.mv1`(高さ約257・約16000ポリゴン・フレーム70・アニメ93)、テクスチャは `Texture/ButcherDemon_BaseColor.png`(2048)。ゲームの敵のクラスは 12/30 の「中ボスをゲームに入れた」。
- アニメは海賊のボスと同じ60個(`BossAnim.controller`)＋ `Enemy_Launch`・`Jump_Combat_Loop_0`。アニメ名も海賊と同じなので `BossEnemyPirateAnim.csv` がそのまま使える(Launch / AirFall の key だけ足す)。
- Kingmech のアニメも31個足した(63番目から。名前は Kingmech の mv1 と同じ): `Attack1`〜`5`・`Roar`・`Run`・`Walk_F / B`・`Turn90L / R`・`Turn180`・`KnockStart / Loop / End / Death`・`GetHit_*` 8個・`Death1 / 2`・`JumpStart / Loop / End`・`Idle2 / 3`。素手の攻撃なので武器なしでも合う。外した9個: 銃を撃つ5個、床に埋まる起動ポーズ2個、下半身ごと横を向く `Walk_L / R`(横歩きは海賊の Strafe を使う)。
- 骨は Rigify の形: 腰 `DEF-spine`(5)、頭 `DEF-spine.006`(57)、右手 `DEF-hand.R`(39)、左腕 `DEF-upper_arm.L`(14)。
- 作り方: `../tools/ButcherDemon/README.md`。
- 腕が長いので、膝をつく・倒れるアニメ(Knock_Down 系・Get_Up_Combat・処刑される側など)は指先が床より最大60ほど下に入る。足は沈まない。
- 確認: 全アニメで骨の値が壊れていないこと、腰の XZ が動かないこと、Unity と骨の位置が合うこと(平均0.04cm)、DxLib で撮った見た目。**ゲームでの確認はまだ**。
- 12/30 使う技を4つに決定: ① `Sword And Shield Attack`(両手で跳んで叩きつけ) ② `Combo_Attack_03_04`(回って跳び、片手で叩きつけ) ③ `Combo_Attack_Wave_05_04`(横なぎ。担いだ姿勢で溜める) ④ `Attack3`(踏みつけ)。どれも溜めと隙を長く、振りは速く。見本の動画は `Videos\ButcherDemon\技の見本.mp4`(5技のうち4番は使わない)。武器は下。
- 12/30 武器は石のハンマーに決定: `data/Enemy/ButcherDemon/StoneHammer.mv1`(約8250ポリゴン。元は Unity の `Assets/StoneGolem` のハンマーを1.7倍)。**右手の骨 `DEF-hand.R` の行列(`MV1GetFrameLocalWorldMatrix`)をそのまま `MV1SetMatrix` に入れれば正しく持つ**(ずらし・回転・大きさの設定は要らない)。頭は骨から見て -Z の側。
- 技の3つ(`Sword And Shield Attack`・`Combo_Attack_03_04`・`Combo_Attack_Wave_05_04`)は、ハンマーが床で止まるように書き出しのときに右腕と手首を直している(`ButcherDemonTool.FixHammer`)。ほかのアニメは直していないので、立ち・歩きは Kingmech の `Idle3`・`Walk_F` を使う。

### 2026-12-30 PV を作り直した(`Videos\プロモーション\忍_PV_v2.mp4`)
- ゲーム本体は変えていない。コピーに自動操作を入れて撮った(作り方は `tools/PromoMovie/README.md`)。
- 分かったこと: 列車のエンディング(トンネルを抜けて街が見える所)は、操作を止めた瞬間の向きのまま立つので、横を向いていることがある。`TunnelEnding` で進む向きに `SetFacing` すれば前を向く(**ゲームは未修正**)。

### 2026-12-30 中ボスをゲームに入れた(`BossEnemyButcher`)
- **試し方**: トレーニング → 敵の種類「中ボス」・敵の動き「通常」。ステージにはまだ置いていない(置くときの type は `BossEnemyButcher`)。名前「石槌の鬼」は仮。
- 新しいステートは足していない。`Character/Enemy/ButcherDemon/BossEnemyButcher` と、ハンマー `Part/ButcherHammer`(右手の行列をそのまま入れるだけ)。
- 動き: 遠い=`EnemyChase` で歩く / 280以内=横なぎか踏みつけ / 400〜1000=回転からの叩きつけで跳ぶ / 正面から120度より後ろ・220以内=踏みつけ / 3回攻撃したら次は大技。回り込み(Caution)・後ずさり(Back)・ガードはしない。
- 技は4つとも `EnemyAttackPre`→`EnemyAttack`→`EnemyAttackEnd`。違いは `data/Enemy/CSV/ButcherDemon/BossEnemyButcherAttack.csv` の行だけ。跳ぶ距離・大技の回数は `BossEnemyButcher.cpp` の定数(CSV の attackRange を長くすると Chase が遠くで止まるため)。
- 攻撃判定は今までの敵と同じ見えない球1つ(`AttackCol`)。ハンマーには付いていかないので、頭が来る位置に CSV で合わせた。`AdjustAttackTarget` で、踏み込み先を判定の中心がプレイヤーに重なる所まで手前にしている(真上まで進むとハンマーが通り過ぎる)。
- 被弾: 溜め〜後隙は怯まない、それ以外は怯む(吹き飛ばない)。殴られ続けてもクールタイムが明けたら攻撃を返す。HP2000(仮)、0になったら普通に倒れる。大きさは1.4倍(約360)。
- アニメの CSV は、立ち・歩き・被弾・ダウン・死亡を Kingmech のものにした(海賊のものはハンマーが床に埋まる)。
- F8 で攻撃 CSV と EnemyStatus、I でアニメ CSV を読み直せる。
- 確認: Debug・Release(x64)のビルド。ゲームのコピーを自動操作で動かし、4技が当たる瞬間・大技の順番・怯み・反撃・死亡・HPバー・メニューの表示を見た。**手で遊んだ手応えの調整と、音・回避できるかの確認はまだ**。
- まだ: HP0の確殺、登場演出、工業区画への配置。

### 2026-12-30 中ボスの大技にスーパーアーマーを付けた
- **決定**: 体が黒く染まる＋白いふち(元の質感を少し残す)・付くのは大技(index 0)だけ・崩せる条件はガードブレイクと同じ・崩した報酬はダウンだけ。
- **見た目**(ユーザーOK): `LitModelPS.hlsl` の `ArmorBuffer`(b9)。高さで足元から頭へ染める(10F)、終わると頭から引く(15F)。ハンマーも一緒。値は `EnemyBase.cpp` の `kArmor〜`(ふちの細さ `kArmorRimPower`・残す質感 `kArmorTexture`)。`EnemyManager` が `UpdateArmorLook`・`BeginArmorLook/EndArmorLook` を呼ぶ。ほかの敵にも付けるときは `IsArmor()` を上書きする。
- **アーマーの間**: 溜めの始まり〜叩きつけの判定の終わり(`BossEnemyButcher::IsArmor`)。ダメージは入るが止まらない。
- **崩す**: `EnemyBase::IsBreakAttack`(溜め攻撃・スキル強の打ち上げ・スキル弱の各段の最後の一撃。`EnemyGuard` のガードブレイクもこれを使う) → `StartArmorBreakEffect`(白い閃光と黒い破片。音はガードブレイクと同じ) → `EnemyKnockDown`(第2引数 true でアニメを流す)。ダウンは `knockDownTime`=120F＋起き上がり(全部で約210F)、その間は殴ってもダメージだけ。
- **ほかの3技**: 溜めと後隙は殴れば怯む、振っている間は怯まない。溜めを2回止められたら(`kInterruptMax`)次は大技(ハメ防止)。攻撃の回数は後隙の前(`NextAfterAttack`)で数えるようにした(後隙で怯むと数えられないため)。
- 自動操作で確認: 溜め攻撃・スキル強・スキル弱の1段目の最後の一撃で崩れる(スキル弱の途中の当たりでは止まらない)、弱では止まらない、溜め中に2回止めると大技。まだ: 手で遊んだ手応え、必殺技で崩れるか(今は崩れない)、雑魚のアーマー。
- (追記)**割れるエフェクト**: `data/Effect/GuardBreak/ArmorBreakFlash.efk`(白い閃光)・`ArmorBreakShards.efk`(黒い面＋白いふちの破片80枚＋小さい黒い破片30枚)。ガードブレイクの2つを `tools/EfkXml` で書き換えた物で、`.efkefc` も同じフォルダ。破片の画像 `Texture/AB_Shard.png` は `../EffectTools/ArmorBreak/gen_shard.ps1` で作る。破片は体に隠れないよう Zオフセット130。再生は `EnemyBase::PlayBreakEffect`(ガードブレイクと共通)、大きさは `kArmorBreakEffectScale`(26)。ガードブレイクの紫は変えていない。

### 2026-12-30 中ボスに音とエフェクトを付けた
- 全部今ある素材(Kingmech のもの)を使った。`BossEnemyButcher::UpdateMotionEffect`(アニメの更新の後)で、ステートとアニメのフレームに合わせて出す。値は .cpp 先頭。

| 場面 | 音 | エフェクト・揺れ |
|---|---|---|
| 大技の溜め始め | BossRoar(割れたら10Fで消す) | 黒く染まる(前から) |
| 大技 | BossSwing → BossPunch | GroundPunch(16)＋土煙(7)＋大きい揺れ |
| 回転からの叩きつけ | BossSwing → BossPunch | GroundPunch(10)＋小さい揺れ |
| 横なぎ | BossSwing | SweepWind(14) |
| 踏みつけ | BossStomp | 土煙(9)＋小さい揺れ |
| 歩き | BossStep(6・31F) | なし |
| ダウン・死亡 | BossStomp(11F・12F) | 土煙(10)＋小さい揺れ |

- 当たる瞬間は攻撃CSVの `seFrame`(CSVの音と同じ)。振る音はその8F前(`kSwingLeadFrame`)。叩きつけの場所は当たり判定の真ん中の床。
- 大技の土煙は大きいと後隙のボスが隠れるので小さくしてある。
- 自動操作で確認: 音が鳴るフレーム、エフェクトの場所、風の向き。まだ: 実際に聞いた音(音量・合っているか)、手で遊んだときの揺れの強さ。

### 2026-12-31 チャプター0のフェーズ1〜3の敵を変えた
- `Enemies004.csv`: フェーズ1 = 剣1(3→1)、2 = 剣3(銃1＋剣1→剣3)、3 = 銃2(剣2→銃2。銃兵はここで初登場)。4〜6はそのまま。グループ・性格(1・2 = NoGuard、3 = EasyBreak)もそのままなので `PhaseStage004.csv` は変えていない。
- 考え方(ユーザー): 新しい敵を初めて出すときは数を絞る。ほかのチャプターもこれから見直す。
- 扉は2か所のまま: 3両目の入口はフェーズ3、5両目の入口はフェーズ5で開く。
- Unity の `TrainStageScene.unity` も同じ配置にした(Unity を閉じた状態でシーンのファイルを直接書き換えた)。
- 確認: ゲームのコピーでフェーズ1〜3を出して、種類・数・位置・性格と、物に埋まっていないことを見た。まだ: 通して遊ぶ(フェーズ2の3体の強さ、フェーズ3の銃兵で部位破壊を覚えられるか)。

### 2026-12-31 チャプター1のフェーズ6を剣2＋バズーカ1にした
- `Enemies006.csv` のフェーズ6(中庭): 剣3(Idle) → 剣2(Patrol)＋バズーカ1(Watch、奥の真ん中)。バズーカ兵はここで初登場。ほかのフェーズはそのまま。
- 巡回: 南側 (-2050, z4050↔4700)、西側 (-2350, z4800↔4350)。どちらも端で60F待つ。
- **同じグループに Idle(最初から発見済み)の敵がいると、`UpdateGroupAlert` で全員すぐ気づく**ので、バズーカ兵も Watch にした。巡回・見張りの敵と Idle の敵は同じグループに混ぜないこと。
- Unity は `GameDataSync.Apply` で `TutorialStageScene` に読み込み直した(Check で全部「同じ」)。`TutorialStageTool.BuildCourtyard` の中は前の配置のまま(作り直さない)。
- 確認(ゲームのコピー): 剣2体が往復し、x=-1450 のプレイヤーには気づかない。x=-1750 に立つと1体が見つけて3体とも戦い出し、バズーカも撃つ。まだ: 通して遊ぶ。
- **見つけた問題**: x=-1750 でロケットに当たると、街の溝(中庭の東の端 x=-1050 の先)まで飛ばされて落ちる。敵は端で止まって追ってこない。登り直しになる。→ 下の壁で直した。
- **見えない壁**: `Gates/Stage006.csv` に `CourtyardEdge_Wall`(モデルなし、x=-1050〜-950、z3750〜5350、高さ10m、closePhase 6・openPhase 7)を足した。フェーズ6の間だけ中庭と溝の境目をふさぐ。扉と同じなのでカメラも当たって寄る(ユーザーの了承済み)。ロケットは通る。コードの変更なし。
  - **Unity の `GateAssetTool.ExportTutorialGates` で書き出し直すと消える**(手で足した行)。
  - 確認(ゲームのコピー): x=-1750 でロケットに当たっても x=-1091 で止まり、中庭に残る。フェーズ7では壁が無く通れる。
  - **気になる点**: 壁に背中がつく(x=-1091)と、カメラが寄りきってプレイヤーが画面から消える(一人称のようになる)。1.5m離れると普通に映る。直すなら、この壁だけカメラ用の箱(`Gate::m_camHandle`)を作らない設定を足す。未決定。
- **ロケットの着弾点の高さをバズーカ兵の足元にした**(`EnemyBazooka::OnAttackFire`。x・z は撃った瞬間のプレイヤー、y は `m_rb.GetPos().y`)。前はプレイヤーの y も使っていたので、ジャンプ中に撃たれると予告の円と着弾点が空中に出ていた。
  - バズーカ兵とプレイヤーの床の高さが違う場所では、円が埋まるか浮く(真下の床を探すとコードが増えるので、ユーザーの判断でこの形)。配置は同じ高さの床にすること。
  - 確認(ゲームのコピー): プレイヤーが高さ 2.5m の空中にいるときに撃たせて、円が地面に出て、地面で爆発した。Debug・Release(x64)ともビルドは通った。

### 2026-12-31 チャプター2の広場に、上から降ってくるフェーズ2を足した
- フェーズ1(剣2・銃1)を全滅させると、フェーズ2で剣2＋バズーカ1(グループ A2)が広場の真上から降ってくる。全滅で3になり、広場の出口の扉が開く。
- **前の2以降は番号が1つずつ後ろにずれた**(ボスは 13 → 14)。`Enemies005.csv`・`PhaseStage005.csv`・`Checkpoints/Stage005.csv`・`Gates/Stage005.csv` を直した。これより前のログと `tools/CyberStage/ステージ1_設計.md` のフェーズ番号はずれる前のもの。
- 新しい initialState `Drop`(`EnemyInitialState::Drop`): `CreateEnemy` で配置した場所の `kDropHeight`(1200、EnemyManager.cpp 先頭)上に出し、`EnemyBase::SetDropState()` で `EnemyAirFall` へ。着地したら戦い始める。配置の y は床の高さを書く。
- Unity: `EnemySpawnInitialState` に `Drop`、`GateAssetTool` の CyberGates の番号も直した。`GameDataSync.Apply` で `CyberStage1Scene` に読み込み直し、Check で全部「同じ」。
- 確認(ゲームのコピー): 3体が降りて着地 → 戦う → 全滅で3 → 出口が開いて縦穴に入れる。Debug・Release(x64)ともビルドは通った。まだ: 通して遊ぶ、降りている間に攻撃を当てたとき。
- **着地の音**: `EnemyAirFall` の着地で `Land`(プレイヤーの着地と同じ音)を鳴らす。空中コンボの後の落下・段差から落ちたときも鳴る(ユーザーの了承済み)。ゲームのコピーの記録で、降ってきた3体と、浮いてから落ちた1体の着地で鳴らす処理が呼ばれるのを確認した。耳ではまだ聞いていない。
- 着地のエフェクト・カメラは無い(土煙は付けないことにした)。着地してから動き出すまで約2秒(Idle)。

### 2026-12-31 チャプター2のフェーズ8を中ボスに、フェーズ10を減らした
- フェーズ8(工業区画): 剣4・銃2 → 中ボス `BossEnemyButcher` 1体(-2150,-100,28100、Idle、グループ D)。倒すと縦穴の扉が開く。
- フェーズ10(閉じた部屋): 剣4 → 剣2(銃1・バズーカ1はそのまま)。部屋の外の通路の剣は谷と同じ F だったので `E2` に分けた(前は残して進むと谷の出口が開かなかった)。
- Unity: `EnemySpawnType` に `BossEnemyButcher` を足し、`GameDataSync.Apply` で `CyberStage1Scene` に読み込み直した(Check で全部「同じ」)。ゲームのコードは変えていない。
- 確認(ゲームのコピー): エリアに入ると中ボスが歩いて来て攻撃する。倒すと9へ。部屋の4体で11へ。通路の剣が残っていても谷の8体で13へ進む。
- **見つけた問題(未対応)**: 中ボスとプレイヤーの間に車(工業区画の左の白いバン)があり、距離が400〜1000だと、車に向かって跳ぶ叩きつけと大技を繰り返して、回り込まない(当たらない)。プレイヤーが車の裏に立ち続けると安全地帯になる。`SelectAttackIndex` が間の壁を見ていないため。
- 中ボスの登場演出・HP0の確殺はまだ。曲もステージの曲のまま。

### 2026-12-31 Kingmech の目の光を死ぬまで出す
- 目の光(`EyeGlow`)を `KingmechAppear` から `BossEnemyKingmech` に移した(`LightEyes / UpdateEyes / StopEyes / GetEyePos`。位置・大きさの値も `BossEnemyKingmech.cpp` 先頭)。12/15 の「195F で目を消す」は無くなった。
- `ApplyPos` の最後で頭の骨に合わせて動かす。登場演出では今まで通り 40F で光り、演出が無いとき(ボス戦から再開・トレーニング)は最初から光る。
- 消えるのはトドメで真っ二つになったとき・普通に倒れたとき(`m_isLifeZero`)・ボスが消えたとき。
- 確認(ゲームのコピー): 登場演出 → 戦闘、ボス戦から再開で、目が光って頭についてくる。トドメは頭が下を向くので目は画面に映らない。Debug・Release(x64)ともビルドは通った。まだ: 手で遊ぶ確認。戦闘中は距離があるので光は小さく見える(大きくするなら `kEyeEffectScale` 30)。

### 2026-12-31 列車のエンディングに声のクレジット(COEIROINK)を足した
- プレイヤーの声は COEIROINK の「アンジーさん」、ウミは「つくよみちゃん」。`EndingUI::DrawCredit` の `kCredits` に `Voice (Player)` / `COEIROINK:アンジーさん` と `Voice (Umi)` / `COEIROINK:つくよみちゃん` を足して4枚にした(`TunnelEnding.cpp` の `kCreditNum` も 4)。そのぶんロゴが 516F(約8.6秒)遅く出る。
- 規約(https://coeiroink.com/terms): クレジット必須で「COEIROINK:声の名前」。別のキャラに声を当てるときは、どのキャラが誰の声か分かるように書く。グロテスクな作品はゾーニング(注意書きなど)が必須。アンジーさんは法人の商用だけ「要相談」。つくよみちゃん公式のゲーム向けのクレジットの決まりはまだ読めていない(https://tyc.rei-yumesaki.net/about/terms/credit/ )。
- `DrawCreditLine` を日本語(2バイトの文字)でも切れないように直した。日本語が入る行は `m_nameFontJp`(游明朝・`kNameFontSizeJp` 25)で描く(Times New Roman だと□になる)。
- 確認: Debug・Release(x64)のビルドは通った。ゲームのコピーでクレジットだけを描いて撮り、X から文字に変わる途中と出そろった所を見た。**エンディングを通しての確認はまだ**(曲の長さとの合い方も)。

### 2026-12-31 Kingmech の技選びに距離のルールを戻した
- 11/05 からコメントアウトしていた `BossEnemyKingmech::SelectAttackIndex` の「背後にいたら薙ぎ払い」「遠かったら突進(600〜1500)」を戻した。番号が海賊ボスのままだったので `kSlashAttackIndex`(0)・`kDashAttackIndex`(4)に替えた。どちらでもなければ今まで通り4種からランダム。
- 「何回か攻撃したら全体攻撃」と、近距離の候補の射程の if はコメントのまま(射程を見ると、追いかけないので300〜600で出せる技が無くなる)。
- 攻撃CSVの0番(薙ぎ払い): `colRadius` 0→350、`colForwardOffset` 90→0(ボスのまわり全体に当てる。値は仮)。
- 確認: Debug・Release(x64)のビルドは通った。**ゲームでの確認はまだ**(背後で薙ぎ払いが当たるか・避けられるか、600以上離れて突進が出るか、300〜600で棒立ちにならないか)。
- 未決定: `kFireAttackIndex` は6(ミサイルの雨・Roar)。火炎放射は5番なので、付け間違いかもしれない。

### 2026-12-31 Kingmech にアーマー地面パンチを足した(`KingmechArmorAoe`)
- `Kingmech/State/KingmechArmorAoe.h/.cpp`(vcxproj/filters に登録)。`KingmechMissileTurn` と同じ形の専用ステート。Charge(拳を上げて止まる・90F)→ Slam(同じ Attack4 の続き)→ Recover(90F)。
- **値は攻撃CSVの1番の行**(前は使っていなかった「範囲攻撃」)。溜め=`preTime`、止める姿勢=`preAnimEndFrame`(15)、範囲=`colRadius`(600)、攻撃力40、後隙=`attackEndTimeFrame`。F8 で読み直せる。
- アーマー: `BossEnemyKingmech::IsArmor`(溜め始め〜判定の終わり)。見た目・割れる演出・割れる攻撃(`IsBreakAttack`)は中ボスと共通。割られたら `EnemyGuardBreak` へ移り、今まで通り Y でガトリングを奪える。割られた後120F(`kArmorBreakCoolTime`)は攻撃しない(無いと、奪う前の1発目の直後に次の技を始めた)。
- 出す条件(`CanArmorAoe`、`NextAfterIdle` のミサイルのターンの後): 3回攻撃した(`kLargeAttackInterval`)・ガトリングが付いている・距離が `colRadius` 以内。そろわなければ回数はそのまま待つ。ミサイルのターンに入るときも回数を0に戻す。被弾から直接攻撃に移る所には入れていない(ミサイルのターンと同じ)。
- 予告の円はミサイルの `MissileWarning` を大きくした物(中の円が叩きつける瞬間に外周へ届く速さにしている)。衝撃は `GroundPunch` の50倍。
- ImGui(F2 → Enemy Debug): 「Armor AoE」ボタン、回数・ガトリング・距離の表示、Armor ON/OFF、State に段階。`DebugExecuteAttack` を virtual にして、一覧の1番の Execute・Loop・トレーニングの「攻撃してくる」でもこのステートが出る(Skip Pre は効かない)。
- 自動操作で確認: 350で当たる・760で当たらない・弱攻撃では割れない・溜め攻撃で割れてガトリングを奪い投げ返すまで・3回で出る・6回目はミサイルのターンが先・ガトリング無しと900では出ない。Debug・Release(x64)のビルド。**まだ**: 手で遊んだ手応え(避けられるか・攻撃力)、音、スキルで割る、ステージ1の闘技場での見え方。
- (追記)**大技の判定を `SelectAttackIndex` に移した**: クールタイムの確認の後、ミサイルのターン(`kMissileTurnIndex`=100。攻撃CSVには無い番号)→ アーマー地面パンチ(1)→ 背後 → 遠い → ランダム。`SelectAttackIndex` は番号を選ぶだけで、回数を0に戻す・ステートを作るのは `CreateNextAttack`(攻撃権を取ってから)。`EnemyChase` が毎フレーム確認のために呼ぶので、選ぶ所で回数を戻さないこと。
  - `NextAfterIdle`・被弾中の反撃・`NextOnArrived` の3か所とも `CreateNextAttack` を使う。**殴って怯ませている間も大技が出る**ようになった。大技もクールタイムを待ち、攻撃権を取る。補給の判定は今まで通り別。
  - 自動操作で確認: 待機から・怯みから・追跡から大技が出る、ガトリング無しと900では出ない。Debug・Release のビルド。
- (追記)**ミサイルのターンは、HPが半分以下になったら1回だけ**にした(前は攻撃6回ごと)。`SelectAttackIndex` で `kMissileTurnHpRate`(0.5)と `m_isMissileTurnDone` を見る。フラグは `CreateNextAttack` で出すときに立てる。`m_attackCountSinceMissile` / `kMissileTurnInterval` は削除。上の「6回」の記述は古い。
  - Enemy Debug の表示は `Missile Wait/Done  HP n% / 50%`。「Missile Turn」ボタンは何回でも出せて、フラグは変えない。Reset HP でもフラグは戻らない。
  - 自動操作で確認: 1501では出ない・1500で出る・終わった後は出ない・殴って半分を切ると怯みから出る・満タンでは出ない(3回でアーマー地面パンチは出る)。ImGui の新しい表示は画面では見ていない。
  - 攻撃CSVの6番「ミサイルの雨」は Roar の近接判定だけでミサイルは撃たない。ランダムの候補に残っている。
- (追記)**弾いた後の反撃も `SelectAttackIndex` で選ぶ**(`BossEnemyKingmech::NextAfterParry`。クールタイムを0にして `CreateNextAttack`、攻撃権が取れないときだけ前の薙ぎ払い)。前は0番の薙ぎ払い固定で、弱攻撃を連打すると(ガード率30%)3回たまってもアーマー地面パンチが後回しになっていた(再現で約800F遅れ)。
  - 弾いた後に突進・ミサイルのターン(HP半分以下)も出るようになった。連打の自動操作4本で、3回たまって弾いた5回とも次がアーマー地面パンチだった。
- (追記)**アーマー地面パンチは、攻撃1・2回目は33%(`kArmorAoeRate`)、3回目からは必ず**(`CanArmorAoe`)。0回(出した直後)は出ない。ガトリング・距離の条件は同じ。1回目33%・2回目22%・3回目45%で、平均すると約2.1回ごと。
  - `CanArmorAoe` は呼ぶたびに抽選するので、ImGui の表示などから毎フレーム呼ばないこと。10万回ずつ数えて 0%・32.9%・33.0%・100% を確認した。

### 2027-01-02 雑魚の敵のボイスを入れた
- **呼ぶ側は場面を渡すだけ**: `SoundManager::PlayEnemyVoice(EnemyVoice)`。割合・優先・本数は `SoundManager.cpp` 先頭の `kEnemyVoiceInfos`、間隔は `kEnemyVoiceCoolFrame`(40F・敵全体で共通)、音量は `kEnemyVoiceVolumeRate`(1.5)。**割合・間隔・音量は仮**(聞いてから決める)。

| 場面 | 音(`data/Sound/SE/Voice/`) | 割合 | 優先 | 呼ぶ場所 |
|---|---|---|---|---|
| Die | EnemyDie0・1 | 70% | 1 | `EnemyBase::OnDamage`・`DieByStolenWeapon` |
| Blow(叩きつけ・キリモミ・部位破壊) | EnemyBlow0 | 50% | 2 | `EnemyBase::OnDamage` |
| Find | EnemyFind0・1 | 100% | 3 | `EnemyPatrol::Update`(自分で見つけた敵だけ。仲間は `OnAlerted` なので言わない) |
| Attack | EnemyAttack0・1 | 50% | 3 | `EnemyAttack::Enter`(近接だけ・連撃は1撃目だけ・ボスは出さない) |
| Damage | EnemyDamage0・1 | 25% | 4 | `EnemyBase::OnDamage` |

- 間隔中でも、前の声より優先が上なら鳴らす。1回の攻撃で声は1つ。空中で死ぬ予定になった敵(`m_isDieOut`)はその後は黙る。暗殺・確殺される側は無言。ボスは `OnDamage` を自分で持っているので出ない。
- 音は audiostock から。整えるのは `../tools/SePrep/PrepEnemyVoice.sh`(平均の音量をそろえる。番号と声の対応もここ)。ファイルが無かった `ZakoVoice1/2` の読み込みは消した。
- 敵の種類ごとに声を変えるのはまだ要らない(ユーザーの判断)。やるなら `EnemyBase` に種類を返す仮想関数を足して、音の名前に種類を入れる。
- 確認: Debug・Release(x64)のビルド。ゲームのコピー(消音)の記録で、軽い被弾・部位破壊・空中で死ぬ・叩きつけで死ぬ・間隔中の割り込み・6体のうち1体だけ「見つけた」・ロケットでは出ない、を見た。**まだ**: 実際に聞いた音、奪った武器・血殺でまとめて倒したとき、割合の調整。

### 2027-01-02 中ボスのボイスを入れた
- 技の合図なので抽選はせず毎回鳴らす。雑魚の `PlayEnemyVoice` は通さない。呼ぶのは `BossEnemyButcher::UpdateVoice`(`UpdateMotionEffect` の「新しいステートに入った瞬間」)。

| 場面 | 音(`data/Sound/SE/Voice/`) |
|---|---|
| 戦いの始まり(最初に Chase か AttackPre に入ったとき1回) | ButcherRoar |
| 大技(0番)の溜め | ButcherRoar(前は Kingmech と同じ BossRoar) |
| 跳ぶ叩きつけ(1番)の溜め | ButcherGrowl |
| 倒れた | ButcherDie(Roar を0.8倍に低くして2.5秒) |

- 溜めの声は `m_attackVoice` に覚えて、振る音(当たる約14F前)・溜めを止められた・アーマーを割られたときに10F(`kVoiceFadeFrame`)で消す。最初の行動が跳ぶ技なら、始まりの咆哮だけ(うなり声は重ねない)。横なぎ・踏みつけ・被弾は無言。
- 音量は `SoundManager.cpp` の `kButcherVoiceVolumeRate`(1.5・仮)。音は `../tools/SePrep/PrepEnemyVoice.sh` で作る。
- 確認: Debug・Release(x64)のビルド。ゲームのコピー(消音)の記録で、始まり・大技・跳ぶ技・倒れた・溜めを止めた・アーマーを割った、の全部で鳴る/消えるフレームを見た。**まだ**: 実際に聞いた音と音量。

### 2027-01-02 登場演出の途中でステージセレクトに戻ると、煙と風の音が残る不具合を直した
- **原因**: `PlayerStateStartMovie::Exit` が先頭の `m_owner.lock()` が空なら帰っていた。シーンごと消えるときは `~Player()` から `Exit()` が呼ばれるが、デストラクタの中では `weak_ptr` の `lock()` は必ず空になるので、落下の煙(止めるまで出続ける)と風の音(ループ)が止まらなかった。
- **直した所**: ① `Exit` で、プレイヤーが要らない片付け(音・エフェクト)を `lock()` より前にした。② `EffectManager::StopAll()`(再生中の3Dエフェクトを全部止める)を足して、`~SceneMain()` で呼ぶ。再生中のエフェクトはシーンの持ち物ではなく、ゲーム全体で1つの Effekseer のマネージャーが持っているため。
- **ステートの `Exit` を書くときの決まり**: プレイヤー・敵が要らない片付けは、`lock()` の前に書く。
- 音は全停止していない(ループ音は、鳴らした側が `Exit` で止める)。
- 確認: Debug・Release(x64)のビルド。ゲームのコピー(消音)で、チャプター1の落下中・チャプター2の屋上からステージセレクトに戻る → 煙も風も止まり、次のチャプター1にも重ならない。途中で戻らず最後まで見たときは今まで通り。

### 2027-01-02 銃兵(EnemyGunner)が撃つようにした(狙う → 3連射 → リロード)
- くわしい説明(流れ・なぜその形か・調整する場所・確認の問題)は `../進捗/note_銃兵の射撃.md`。クラス図・持ち方・設計の判断を図でまとめたページは `../進捗/銃兵の射撃_クラス設計.html`。
- **流れ**: 狙う60F(45Fまで追う、残り15Fは固定) → 3発(18F間隔) → リロード99F → 横歩き120F。`EnemyGunnerAttack.csv` の index 1〜4 を `nextAttack` でつないだだけで、新しいステートは無い。2.5m以内なら銃床打ち。
- **新しいクラス**: `Gunner/EnemyBullet`(弾。1F60・威力10)、`EnemyBulletCol`(弾の判定)、`EnemyAimLine`(照準線)、`Render/SoftLine3D`(ふちがぼけた光の線)。弾は `EnemyManager` が持つ(`UpdateBullets`・`DrawShots`)。
- **攻撃権**: `AttackTokenManager` に種類(Melee 2 / Shoot 1)を足した。撃つのは同時に1体で、リロードが終わるまで返さない。
- **壁**: 10Fごとに `Stage::CollCheckCameraLine`(閉じた扉も)で調べ、壁があれば撃たずに近づく。見張り中も、銃兵は壁越しに気づかない。
- **保つ距離**: Chase・Caution は `GetKeepDistance()` を使う(標準は今まで通り一番長い射程。銃兵は7m)。
- **撃たない銃兵**: `EnemyPersonality.csv` に `canShoot` の列。`EasyBreak`(チャプター0のフェーズ3)だけ0。
- 銃兵の気づく距離は 500 → 800、銃床打ちの射程は 200 → 250。
- 狙う向きは `m_aimDir` で持つ(`m_targetPos` は連撃の2発目で `EnemyAttack::Enter` が書き換えるので使わない)。構えのアニメは銃口が約20度上を向くので、`EnemyGunnerWeapon::SetAim` で銃だけ狙う向きへ回す。
- **狙う位置(2027-01-03)**: 横はプレイヤーの座標、高さは自分の足元＋100(バズーカのミサイルと同じ考え方)。ジャンプ中でも上を狙わない。高さの違う相手には当たらないので、チャプター2のフェーズ12の高台(5.2m)の2体は下のプレイヤーに当たらない。
- プレイヤーは被弾後180F無敵なので、3発続けて当たってもダメージは1発分。
- 確認: Debug・Release(x64)のビルド。ゲームのコピー(消音・トレーニングルーム)で、立っていると当たる・固定後に横へ1.5m動くと当たらない・壁の裏には撃たない・銃兵2体＋剣兵2体で射撃は最大1体・中断で線と攻撃権が残らない・撃った後に銃兵を消しても弾は飛んで当たる・EasyBreak は撃たない。
- **音(5本入れた)**: `data/Sound/SE/Enemy/` の GunReady(狙い始め)・GunLock(固定=避ける合図)・GunShot・GunReload・GunHitWall(倍率0.6)・GunPunch。狙い始め・固定は `EnemyGunner::PlayAimSe`、発砲は `OnAttackFire`、壁は `EnemyBullet::Update`、リロード・銃床打ちは攻撃CSVの seName/seFrame。候補は `../tools/AudiostockSearch/gunner_se.html`、整えるのは `../tools/SePrep/PrepGunnerSe.sh`。**決定: 発砲 1679730(レーザーガン)・固定の合図 815842・構える 402027・リロード 310996(ボルトだけ)・銃床打ち 1643803**。壁に当たる音(GunHitWall)は選んでいないので鳴らない。発砲は0.42秒、固定の合図は0.25秒(固定から発砲までの15F)に切った。リロードは手がボルトを引く60F・戻す71Fに合うように seFrame 57。鳴るフレームはゲームのコピー(消音)の記録で確認済み、聞いての音量は未確認。
- **まだ**: 弾が壁に当たったときの音と火花は無い。ステージで通して遊んでの難しさ(特にチャプター2の見張りと、フェーズ12の高台の2体)は未確認。

### 2027-01-02 ダッシュ攻撃とジャスト回避後の反撃(`PlayerStateDashAttack`)
- 技は1つで入口が2つ。**ダッシュ中の X**(前は弱攻撃1段目だった)と、**ジャスト回避中の X・Y**(反撃)。`PlayerStateDashAttack(player, isCounter, counterTarget)`。継承元を `PlayerStateAttackBase` に変えた。
- 狙う敵: 反撃は `PlayerStateDodge::OnJustDodge` の `other`(AttackCol)の持ち主を `m_dodgedEnemy` に覚えて渡す(銃兵の弾も持ち主が取れる)。ロックオンより優先、1500 まで。取れない・死んだ・壁越しなら、ダッシュ版と同じ `DecideAttackDirection`(入力→ロックオン→内部ターゲット)。900 まで飛べるのはロックオン中で、ロックオンなしで敵を探す範囲はほかの攻撃と共通の 600(それより遠いと正面へ走って当たる)。いなければ CSV の速さで正面へ。
- 移動: 斬り始めるフレーム(CSV の attackColStart)にちょうど敵の手前 120 へ着く速さを毎フレーム計算。動いた線の当たり判定は無いので、間に壁がある敵へは飛ばない(`CanReach`)。
- 反撃の入力は宙返りの最初から受け付けて覚え、10F から出す。LB を押している間は受け付けない。
- スロー: `PlayerStateJustDodge::Exit` が 1.0 に戻すので、反撃の Enter で 0.2(自分は5倍)をかけ直し、判定が出る直前に戻す(スロー中はヒットストップが入らないため)。途中で抜けても Exit で戻す。
- 無敵: Enter で `m_isInvincible` を立てて Exit で消す(**ダッシュ版も最後まで無敵**。ユーザーの指定)。
- 後隙: 18F から回避・ジャンプ、20F から X で弱攻撃1段目。
- アニメは `Run_Attack_01`(Player03.mv1 に入っていた走り込みの横なぎ。前の `Dash_Air_Attack` は空中で浮いた姿勢なので使わない)。`ComboChain01.csv` の14番を入れ直し(威力50・吹き飛ばしなし)、29番に反撃を足した(威力100・吹き飛ばす・全体のヒットストップ8F・カメラの揺れ)。**威力などの数値は仮**。
- 確認: Debug・Release(x64)のビルド。ゲームのコピー(消音・自動操作)で、ダッシュから1体/5体/近い敵/敵なし、X での弱攻撃へのつなぎ、剣兵への反撃(前・後ろの回避)、銃兵の弾を避けて800先の銃兵へ反撃、回避中に敵が死んだ場合、押さない場合にスローが戻ることを見た。
- **まだ**: 手で遊んだ手応え、ボス・中ボスへの反撃、壁越し・段差、ロックオン中に別の敵を回避した場合。SE は通常の振りの音のまま。

### 2027-01-02 強敵挑戦(石槌の鬼・鋼の王と1対1)をステージセレクトに足した
- 場所は「A 摩天楼の屋上」(案は `../tools/BossArenaMock/`)。戦う所は 36×36m(x ±1800、z -400〜3200、真ん中は z1400)。プレイヤーは原点、ボスは真ん中。縁の見えない壁は ±2050。
- **Unity**: `ninja_motion/Assets/Editor/BossArenaTool.cs` → `Assets/Scenes/BossArenaScene.unity`。調整した後は `BuildShotsExport`(作り直す)ではなく `OpenAndExport`(書き出すだけ)を使う。
  - ゲームのカメラは5000までしか描かないので、まわりの街は別のモデル `data/Stage/BossArenaBack/BossArenaBack.mv1` に分けた。`Stage::DrawFar` がファー 40000 で先に描き、Zを消してから屋上を描く(フォグは `Stage.cpp` 先頭の `kFarCity〜`)。血殺のステージの色変えは街にはかからない(血殺中は背景の塗りで隠れる)。
- **ゲーム**: `StageType::BossKingmech`(6、番号 008)・`BossButcher`(7、番号 009)。ステージのモデルは共通で、敵の配置・フェーズの CSV だけ違う。`StageInfo::isBossChallenge` で見分ける。
  - フェーズ: 1 = 2F待つだけ(Init の順番のため) → 2 = ボス(`BossAppear`)。`Enemies008・009.csv` は手で書いた物(Unity からは書き出さない)。
- **タイム**: ボスが生きている間だけ進む(`SceneMain::IsChallengeTimeStopped`。登場演出・トドメのムービーは入らない)。最速は `Save/BestTime.txt`(「ステージ番号 フレーム」)。リザルトの「新記録」もタイムで決まる。ランク・点数は今までの計算のまま。
- **直した不具合**: リザルトの「新記録」が全ステージで出たままにならなかった(フレームが300で止まるのに点滅が318まで続き、消えた瞬間で止まっていた)。`ResultUI.cpp` の `kEndFrame` を点滅の終わりにした。
- **再戦**: ゲームオーバーの A は、登場演出なし・タイム0から。リザルトの Y(リトライ)は登場演出から。
- 名前・説明文・目標タイム(鋼の王120秒・石槌の鬼90秒)は仮。
- サムネイル `data/UI/StageSelect/stage6.jpg`(鋼の王)・`stage7.jpg`(石槌の鬼)はゲームで撮った画面から切り出した(1076x720)。ローディング画面も同じ画像。
- 確認: Debug・Release(x64)のビルド。ゲームのコピー(消音・自動操作、Release)で、セレクトの表示、両ボスの登場〜撃破〜リザルト、Kingmech にやられてからの再戦、遅いタイムで最速が上書きされないこと、「新記録」の表示、リザルトの Y で同じボスのローディングに戻ること、縁の四辺と四隅に走り・ジャンプ・回避で押し付けても ±1959 で止まって落ちないことを見た。撃破は一時コードで起こした。
- **まだ**: 手で最後まで戦った確認(広さ・カメラ・難しさ)、壁キックや必殺技での縁。中ボスは登場演出・専用の曲・トドメが無い(曲は Kingmech と同じ)。

### 2027-01-02 「ボスチャレンジ」を1行にまとめ、中で2体に分かれる形にした
- ステージセレクトは5行(闇路の鉄棺・影渡りの操車場・紅雨の機巧都市・**ボスチャレンジ**・トレーニング)。ボスチャレンジで A を押すと、左の一覧が「石槌の鬼・鋼の王」に入れ替わる。B で元の一覧に戻る(元の一覧の B は今まで通りタイトルへ)。上の欄の「強敵挑戦」は、画面では「ボスチャレンジ」と出す。
- `StageSelectScene`: 並びは .cpp 先頭の `kSelectStages` と `kBossStages`。ボスチャレンジの行はステージではないので `kBossGroup`(= `StageType::Num`)で表す。**ボスを増やすときは `kBossStages` に足す**(左の一覧・「撃破 1 / 2」の数にも入る)。
  - 開いている一覧とカーソルは static(`s_isBossList`・`s_bossCursor`)なので、リザルトやポーズから戻ると2体の一覧に戻る。
- `MenuUI`: `ChangeList`(項目を上から順に差し込む。進むと右から、戻ると左から)と `SetShowBackGuide`(下に「B 戻る」)を足した。使わなければ今までと同じ動き。
- 画像: ボスチャレンジの行は `data/UI/StageSelect/boss.jpg`(stage7 と stage6 を斜めに割った物)。作り直しは `../tools/StageSelectMock/MakeBossImage.ps1 画像のフォルダ`。
- 確認: Debug・Release(x64)とも新しいソースでビルド済み。ゲームのコピー(消音・自動操作、Release)で、2つの一覧の行き来、入れ替わりの途中の連打、両ボスの開始、石槌の鬼の撃破後・鋼の王のポーズからの戻り先(2体の一覧)、B 2回でタイトルへ・入り直すと元の一覧、ポーズ画面の見た目が変わらないことを見た。
- 確認のコツ: ユーザーが同時に遊んでいるとコントローラーの入力がコピーにも入る。コピーでは `Input.cpp` の実機の入力を切る。

### 2027-01-03 中ボスの登場ムービーの案(モックアップだけ、ゲームは変えていない)
- 動画ファイルではなく、ゲームの中でカメラとモデルを動かす形をおすすめした(プレイヤーの画面からそのままつながる・調整がすぐできる)。
- 案は `../tools/BossMovieMock/`。操作できるまでの長さは A 6.0秒 / B 8.1秒(歩きを伸ばした後) / C 5.3秒 / D 3.2秒。場所は A〜C がチャプター2の工業区画、D が摩天楼の屋上。**B に決定**。
- 位置・カメラ・フレームの数字は `capture/A〜D.txt` にあるので、ゲームに入れるときに使える。

### 2027-01-03 中ボスを倒した後、扉が開くところをカメラで見せる(GateOpenCamera)
- **流れ**: チャプター2のフェーズ8(石槌の鬼)を倒す → 90F 待つ(ゲーム内の時間。スロー中はゆっくり数える。倒れるアニメ `Death2` は30F・速さ0.4なので75Fで終わる。血殺・暗殺・イベント・ガードブレイクのチャンス中なら終わるまで待つ) → 入力を止めて扉へカメラが飛ぶ(30F) → 扉が開く(Gates の CSV のまま 30F 待ち＋50F) → 120F で追従カメラへ戻り、着いたら操作できる。操作できない時間は約2.4秒。
- **遷移表のイベント `GateOpen`**: `8,AllDead,D,9,GateOpen,Shaft2_Shutter,90`(eventParam=Gates の CSV の扉の名前、eventDelay=見せるまでのフレーム)。ほかの扉も遷移表に書くだけで使える。
- `PhaseManager`: `IsGateMovieReady` / `TakeGateMovie` / `GetGatePhase`。**扉の開け閉めは `GetGatePhase()` で行う**(演出を待っている間は前のフェーズを返すので、カメラが向く前に開かない)。F4 などで先へ進んだら演出はやめて、ふつうに開く。
- `SceneMain::UpdateGateMovie`: `PhaseManager::Update` の直後。入力止め(`SetIsEventPlaying(true)`)とカメラの切り替えは**同じフレームで**行う(追従カメラはブレンド中でなければ毎フレーム入力止めを解くため)。
- `GateOpenCamera`(使っていなかった `Stage1FazeCamera` を作り替えた。Type 5): プレイヤーのいる側の、扉から7m手前・1m上から見る。調整は .cpp 先頭の `kShowFrame` / `kDistance` / `kHeight`。カメラの当たり判定はしない(線が扉に当たって寄るため)。`GetOverrideBlendSetting` は書かない(書くと戻ったときに向きが引き継がれない)。
- 確認: Debug・Release(x64)のビルド。ゲームのコピー(消音・自動操作)で、ふつうに倒す・血殺で倒す(終わってから始まる)・演出中にスティックとボタンを押し続ける(動かない、戻ると動ける)・待っている間に F4・次のチェックポイントからの再開(演出なしで開いている)を見た。撃破は一時コードで起こした。
- **まだ**: 手で戦って倒した確認。カメラが中ボスの死体のすぐ上を通ることがある。扉が開く音は無い。

### 2027-01-03 石槌を正しく握らせた・登場ムービーのB案を直した
- **石槌(`ButcherHammer`、ゲーム本体)**: 右手の骨の行列をそのまま入れていたので、柄が手の甲の側にあった。持つ位置 `m_gripMatrix`(.cpp 先頭の `kGripCenter` / `kGripOffset` / `kGripAngleY`)を掛けて手のひらに合わせた。柄に沿って22ずらしたので、柄頭が手から離れている。
- 右手の指は待機・吠えるなどで開いていたので、コンストラクタの `SetGripFinger()` で握った形に固定した(`Combo_Attack_Wave_05_04` の8コマ目の指を、複製したモデルから `MV1SetFrameUserLocalMatrix` で写す)。どのアニメでも右手は握ったまま。攻撃の当たり判定は変えていない。
- 確認: 撮影用のコピーで、歩き・Sword And Shield Attack・Combo_Attack_03_04・Combo_Attack_Wave_05_04・Attack3・Roar を撮って握りが外れないことを見た。本体は Debug・Release(x64)をビルドしただけで、戦っての確認はまだ。
- **待機は `Idle3`**(Kingmech のアニメ、160F・0.5倍速)。体の上下が2.6cmしかなく止まって見える。B案では1.45倍速にして、背骨・肩・腕・首をコードで動かす息(110F周期)を足した(`capture/MovieMock.inl` の `Breath`)。**ゲーム本体の待機はまだ前のまま**。
- B案: 剣兵は `Kirimomi` の50コマ目で止めて起き上がらない、床の血は殴った所とバンの前(`BloodDecalManager::Spawn`)。カメラの手前の距離が10だと遠くでエプロンに赤い体が透けるので、引きのカットは100にした(ゲームの追従カメラは100、暗殺のカメラは10)。剣兵の歩きはゆっくり・長めにした(3.2→2.1cm/F、写っている時間 1.7→3.2秒。アニメの速さ0.41で足が滑らない。`Walk_Loop_F_0_RM` はアニメ1コマで約5.1cm進む)。操作できるまで8.1秒。

### 2027-01-03 中ボス(石槌の鬼)の登場ムービーをゲームに入れた(B案)
- **流れ**: チャプター2で `Area_Industrial` に入る(フェーズ7→8)→ 歩く剣兵を横から → 見上げると壁だと思った物が鬼 → 横なぎ(w169)→ バンにぶつかる(w194)→ 吠える(w250)→ プレイヤーの後ろまで引く → w382 で操作できる。実フレームで485(約8.1秒)。
- **部品**(どれも `Character/Enemy/ButcherDemon/`、カメラだけ `Camera/CameraState/`):
  - `State/ButcherAppear`: 監督。時計 `m_time`(w)を1つ持つ。鬼のアニメの表 `kAnimKeys`・合図の表 `kCues`(揺れ・ヒットストップ・エフェクト・血・音)。
  - `ButcherAppearCamera`(Type 35): `Phase`(Side / LookUp / Hit / Crash / Roar / Back)ごとの `UpdateXxx`。位置・注視点・視野角は .cpp 先頭の定数。時間は `SetTime` でもらう。ニアは w335 まで10・そのあと100。ステージとの当たり判定はしない(`IsStageCollisionCamera`)。
  - `Part/ButcherMovieVictim`: 殴られる剣兵役。見た目だけで、敵として数えない。戦いの間も死体のまま残り、鬼の死体と一緒に消える。
  - `Part/ButcherIdleBreath`: 待機の息。骨を回すだけ。**今はムービーの間だけ**(`Start` / `Stop`。戦闘の待機は前のまま)。
- w は「タイムスケールを掛けて進む時間」なので、ヒットストップで鬼・剣兵・カメラが一緒に止まる。位置は中ボスの出現位置が原点(+Z が奥)。数字は `../tools/BossMovieMock/capture/B.txt` と同じ。
- **遷移表のイベント `MidBossAppear`**(`PhaseStage005.csv` の 7→8)。`BossAppear` にしなかったのは、ボス戦の視野角・曲の切り替えが付くのと、ボスチャレンジ(009)が `BossAppear` を使っていて同じムービーが流れてしまうため。敵側は `EnemyBase::StartMidBossMovie()`(標準は false)。
- **チェックポイント**: ムービーでプレイヤーを z26750 へ移すので `CP_Industrial`(z26170)を飛び越える。終わったら `PhaseManager::TakeMidBossMovieEnd` → `CheckpointManager::ActivateByPhase(8)` で踏んだことにする(ゲージ・回復のご褒美も入る)。
- ムービーで吠えるので、戦いの始まりには吠えない(`m_isStartRoared`)。
- 確認: Debug・Release(x64)のビルド。ゲームのコピー(消音・自動操作、Release)で、歩いて入る → ムービー(485F、モックとコマを並べて同じ)→ 操作できる・戦いが始まる → 倒すと扉の演出、ムービー中に A を連打しても動かない、ゲームオーバーから `CP_Industrial` で再開してムービーなし、ボスチャレンジは前のまま、ボスのフェーズの手前へ飛ぶ処理(F4)を見た。撃破・死亡は一時コード。
- **まだ**: 手で遊んでの確認、**音は耳で聞いていない**(うなる=VoiceButcherGrowl、振る=BossSwing、当たる=PartBreak＋VoiceEnemyDie0、車=BossStomp、吠える=VoiceButcherRoar)。ムービーを飛ばすボタンは無い。
- 設計の解説(図と、再生できるタイムラインつき): https://claude.ai/artifact/V8bkm4pJDp5UJ2JDSdZdkJ (自分だけが見られる)。剣兵の断末魔は確認の後に足したので、ビルドだけで鳴るところは見ていない。

### 2027-01-03 中ボスのムービーと戦闘の曲
- 流れ: ステージの曲 → ムービーが始まると `MidBossMovie`(60F) → **鬼が吠えた瞬間に `MidBoss`**(10F) → 倒して次のフェーズに進むとステージの曲に戻る(90F)。チェックポイント(CP_Industrial)からの再開は始めから `MidBoss`。ボスチャレンジの中ボスも `MidBoss`(鋼の王は `Boss` のまま)。
- **曲を決めた**(1/3、ユーザーが audiostock で選んで購入): ムービー=1198157「和風・和楽器♫静寂・不気味・緊張感ループ」(`as_midboss_movie_1198157.ogg`)、戦闘=909596「悪魔的な鬼の宴　和風ロックループ」(`as_midboss_909596.ogg`。割れないように -1.3dB。BPM98 の48小節ちょうどで、頭から尻までそのままループ)。元の mp3 を ffmpeg の libvorbis -q:a 6 で ogg に。替えるときは `SoundManager.cpp` の表のファイル名を変える。
- 作り: `EnemyBase::GetBossBgm()`(標準 `"Boss"`、`BossEnemyButcher` は `"MidBoss"`)、`PhaseManager::PlayBossBgm`・`SetStageBgm`・`m_isMidBossBattle`。ムービーの曲と吠えたときの切り替えは `ButcherAppear`。
- 確認: Debug・Release のビルド。コピー(消音)で鳴らした曲の名前を記録し、ムービー→戦闘→撃破、やられて再開→撃破、ボスチャレンジ2つ、ムービー中の F4 を見た。**音は聞いていない**。

### 2027-01-03 石槌の鬼の息をアニメにした・中ボスの曲の候補
- 骨をコードで回す `ButcherIdleBreath` をやめて、息をする待機アニメ **`Butcher_Idle`** を `ButcherDemon.mv1` に足した(94個目)。作り方は `../tools/ButcherDemon/README.md`。動く幅は前のコード版とほぼ同じ。
- アニメCSVの `Idle` を `Idle3` → `Butcher_Idle`(0.5倍)にしたので、**ムービーだけでなく戦闘・ボスチャレンジの待機も息をする**。前に戻すならこの1行を `Idle3` に。
- 確認: ほかの93個のアニメは変わっていない(最大 0.054cm)。Debug・Release のビルド。コピーでムービーとボスチャレンジを撮った。手で遊んでの確認はまだ。
- 中ボスのムービー・戦闘の曲の候補を `../tools/AudiostockSearch/bgm_candidates.html` の先頭に足した(ムービー5・戦闘7)。ムービー 1198157・戦闘 909596 に決定。

### 2027-01-03 チェックポイントを取ったときの音
- `CheckpointManager::Activate` でエフェクトと一緒に `PlaySE("Checkpoint")`。始まりから起動済みの物(再開・スタート地点)では鳴らない。中ボスのムービーの後に踏んだことにするときは鳴る。
- 音は `data/Sound/SE/UI/Checkpoint.wav`、音量は `SoundManager.cpp` の `kCheckpointSEVolumeRate`(1.5)。**今は合成した仮の音**(火がボッ＋りん。`../tools/SePrep/MakeCheckpointSe.sh`)。替えるときはこの wav を上書きするだけ。
- 候補は `../tools/AudiostockSearch/checkpoint_se.html`(印は localStorage `checkpoint_picks`)。**まだ決めていない**。
- 確認: コピーで1回だけ鳴ることをログで見た(音は聞いていない)。

### 2027-01-03 ボスを倒してからリザルトまでの間を延ばした
- 原因: `AllDead` は HP が0になった瞬間(`m_isLifeZero`)に満たされるので、石槌の鬼は倒れるアニメ(75F)を待たずに暗転していた(暗転中はゲームの更新が止まる)。
- **石槌の鬼(ボスチャレンジ)**: `PhaseStage009.csv` に待つだけのフェーズ3を足した(`3,Timer,180,-1,GameClear`)。長さはこの180を変えるだけ(実フレーム。ビルド不要)。
- **鋼の王**: `KingmechFinisher.cpp` の `kRestTime` を 70 → 120。ステージ1のボス戦にも効く。**鋼の王の遷移表(008)に待つフェーズを足してはいけない**(先のフェーズがあると、割れたボスを消して通常のカメラに戻す作り)。
- 確認: Debug・Release(x64)のビルド。コピー(消音・自動操作、Release)で、撃破から暗転の開始まで 石槌の鬼 181F(倒れるアニメは約76Fで終わる)・血殺で倒すと同じ181F(アニメは約131Fで終わる)・鋼の王 386F(割れ始めてから180F)。
- **まだ**: 手で遊んだ手応え。待っている間に曲は止まらない(石槌の鬼)。相打ちだとゲームオーバーになるかもしれない(未確認)。

### 2027-01-03 石槌の鬼の登場ムービーをボスチャレンジにも入れた
- チャプター2と同じムービー(`ButcherAppear`、485F・約8.1秒)。`BossEnemyButcher::StartAppearMovie()` を足しただけで、遷移表(009)の `BossAppear` はそのまま(鋼の王と同じ入口)。終わったら今まで通りボス戦の視野角(+20°)・上昇攻撃の倍率が入る。再戦(ゲームオーバーの A)ではムービー無し、リザルトの Y では流れる。タイムはムービー中は止まる。
- **屋上にはバンが無い**ので、`ButcherAppear(owner, hasCar)` の `hasCar` で剣兵の最後だけ変える(チャプター2=true、ボスチャレンジ=false)。false のときは飛んでいる間にちょうど1回転し、寝た姿勢で床に落ちて18Fで滑って止まる。土煙と血もその位置に出す。
  - 位置は `ButcherAppear.cpp` と `ButcherMovieVictim.cpp` の両方の先頭に `kSlideStartPos` / `kSlideEndPos` がある。変えるときは両方直す。
- ムービーを飛ばすボタンは無い(長く感じたら足す)。
- 確認: Debug・Release(x64)のビルド。コピー(消音・自動操作、Release)で、始まり → ムービー(ボタンを連打しても動かない)→ 戦い → 撃破 → 180F 後に暗転、再戦はムービー無し、チャプター2は今まで通り(バンにぶつかる・倒すと扉の演出)を見た。撃破は一時コード。**まだ**: 手で遊んでの確認、音は聞いていない。
- (追記)`ButcherMovieVictim` をユーザーの書き方に直した: 構造体の表(AnimKey・PoseKey)をやめ、`enum class Phase`(Walk / Turn / Fly / Crash / Slide)と `switch`、場面ごとの `UpdateXxx` にした。動きは前と同じ(前の版と全フレームの行列・アニメの切り替えを比べた)。`ButcherAppear` も同じ形にした(Stand / WindUp / Swing / SwingEnd / Roar / Ready。音・血を出す時間は `IsJustTime(時間)` で1回だけ見る)。コピーで前の版と、音・エフェクト・血・揺れ・アニメの切り替えとカメラの種類・視野角の記録が全部同じことを見た(ボスチャレンジ・チャプター2)。`ButcherAppearCamera` も同じ形にした(つながる所は前の Phase の終わりの位置から動く。Crash と Roar はカット)。前の版と位置・注視点・視野角・ニアを全フレーム比べて同じ(時間の刻み6通り、差は最大0.001)。カメラを直した後のゲーム画面はまだ見ていない。
- (追記)namespace に書いていた `struct` 4つを .h のクラスの中(private)へ移した: `SoundManager::EnemyVoiceInfo`・`StageColorGrade::Preset`・`LoadingUI::ButtonDef`・`TutorialUI::ButtonDef`。表は `static const` のメンバーで、値は今まで通り .cpp(namespace のすぐ下)。暗殺・空中暗殺・確殺の `〜Se`(音のタイミングの表)は cpp の namespace のまま。
