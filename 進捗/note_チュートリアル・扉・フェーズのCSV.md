# チュートリアル・扉・フェーズの CSV の仕様と、足し方

(2026-12-01 時点のコードを読んでまとめた。チュートリアルの続きを作るためのメモ)

## 全体の関係

ステージの番号(`StageInfo::enemySpawnNumber`。チュートリアルのステージ=**6**)で、次のファイルがまとめて読まれる。

| ファイル | 中身 | 読む所 |
|---|---|---|
| `data/Stage/PhaseFlow/PhaseStage006.csv` | フェーズの遷移表(台本) | `DataManager::LoadPhaseFlow` → `PhaseManager` |
| `data/Stage/PhaseAreas/Stage006.csv` | EnterArea で使う箱 | `DataManager::LoadPhaseAreas` → `PhaseManager` |
| `data/Stage/Enemies/Enemies006.csv` | 敵の配置(どのフェーズで出るか) | `DataManager::LoadEnemySpawnData` → `EnemyManager` |
| `data/Stage/Gates/Stage006.csv` | 扉(どのフェーズで開け閉めするか) | `Stage::LoadGates` → `Gate` |
| `data/Stage/Checkpoints/Stage006.csv` | チェックポイント(**チュートリアルはまだ無い**) | `DataManager::LoadCheckpoints` |
| `data/Tutorial/Tutorial.csv` | チュートリアルの中身(全ステージ共通の1ファイル) | `DataManager::LoadTutorial`(起動時) → `TutorialScene` |

```
PhaseManager(今のフェーズ番号)
  ├─ フェーズが変わる → EnemyManager::StartPhase(番号)  … Enemies の phase 列が同じ敵を出す
  ├─ 毎フレーム → Stage::UpdateGates(番号)               … Gates の closePhase/openPhase と比べる
  └─ 変わった行の event が Tutorial → 頼みを覚える
        → SceneMain が IsTutorialReady() && CanOpenTutorial() で TutorialScene を PushScene
```

**フェーズの番号が全部の CSV をつなぐ鍵**。番号を変えると、敵・扉・チェックポイントの番号も合わせて変える必要がある。

> 注意: 敵配置の CSV が空(無い)だと、遷移表もエリアも読まれない(`SceneMain::Init`)。

---

## 1. 遷移表 `PhaseFlow/PhaseStage〜.csv`

```
#from,condition,param,to,event,eventParam,eventDelay
0,Start,,1,Tutorial,Move,60
1,AllDead,A,2,None,,
```

| 列 | 意味 |
|---|---|
| from | この行を調べるフェーズ。`0` は始まる前(Start の行だけ) |
| condition | 進む条件(下の表) |
| param | 条件の値 |
| to | 進む先のフェーズ。`-1` で終わり |
| event | 進んだときのイベント(省略・空欄で None) |
| eventParam | イベントの値(Tutorial なら Tutorial.csv の id) |
| eventDelay | 新しいフェーズが始まってからイベントを出すまでのフレーム(空欄で0) |

### 条件 condition

| 名前 | param | 成り立つとき |
|---|---|---|
| `Start` | なし | すぐ(from=0 の行用。**必ず1行要る**、無いと assert) |
| `AllDead` | 空 or グループ名 | 空: **このフェーズで出た敵**が全滅。グループ名: **そのグループの敵(フェーズを問わず今いる全部)**が全滅 |
| `KillCount` | 数 | このフェーズに入ってから N 体倒した |
| `Timer` | フレーム数 | このフェーズに入ってから N フレーム |
| `EnterArea` | エリア名 | プレイヤーの足元が PhaseAreas の箱に入った(名前がエリア CSV に無いと assert) |

気をつけること:
- **AllDead は、敵がいないとすぐ成り立つ**。空の param でそのフェーズに敵が0体、またはグループ名が間違っている(=その名前の敵がいない)と、その瞬間に次へ進む。
- 同じ from の行が複数あると、**上から見て最初に成り立った行**で進む(分岐に使える)。
- 敵はフェーズが変わっても消えない。前のフェーズで出た敵を後のフェーズで待ちたいときはグループ名の AllDead を使う。

### イベント event

| 名前 | すること |
|---|---|
| `None` | 何もしない |
| `Tutorial` | eventParam の id のチュートリアルを、eventDelay フレーム後に開く |
| `BossAppear` | ボス戦の視野角・攻撃の上昇を入れる |
| `GameClear` | to=-1 と一緒に使う。バトル終了の合図(→リザルト) |
| `Ending` | to=-1 と一緒に使う。列車のエンディングを始める(終わったらリザルト) |

### チュートリアルの頼みのしくみ(`PhaseManager`)

- 頼みは**1つだけ**(`m_tutorialId`)。開く前に次の Tutorial の行で進むと上書きされる。
- 待ちのフレームは `m_phaseFrame`(フェーズが変わると0に戻る)。Tutorial でない行で進んでも頼みは消えず、新しいフェーズの頭から数え直す。
- 開けないとき(`SceneMain::CanOpenTutorial`: 血殺中・イベント中・暗殺中・ガードブレイクのチャンス中)は頼みが残り、開けるようになったフレームで開く。
- **リスポーン(チェックポイントから)では、そのフェーズの頭のイベントは起こらない**(`StartFromPhase`)。同じチュートリアルが2回出ることはない。
- 開いている間は SceneMain が止まる(敵・タイム・フェーズも止まる)。

### 今の チュートリアルのステージ(`PhaseStage006.csv`)

```
0,Start,,1,None,,
1,AllDead,T1,2,None,,          ← 倉庫の見張り(暗殺)
2,AllDead,T2,3,None,,          ← 中庭の1体(空中暗殺)
3,AllDead,T3,4,None,,          ← 中庭の3体(戦闘)
4,EnterArea,Area_Goal,-1,GameClear,,   ← 縦穴の上
```
チュートリアルの event はまだ1つも無い(`Tutorial,Move` は列車 `PhaseStage004.csv` の頭だけ)。

---

## 2. エリア `PhaseAreas/Stage〜.csv`

```
#name,posX,posY,posZ,halfExtentX,halfExtentY,halfExtentZ,rotYDeg
Area_Assassin,3150,650,3700,150,150,100,0
```
- 中心の位置と、**半分の**大きさ(cm)。rotYDeg で Y 軸に回せる。
- 判定はプレイヤーの足元の点。
- チュートリアルのステージには `Area_Assassin`(倉庫の手前の通路)・`Area_Battle`(中庭)・`Area_Goal`(縦穴の上)がある。**Assassin と Battle は遷移表でまだ使っていない**(チュートリアルを出すために置いてある)。
- **ゲームの中で編集できる**: ポーズ → ステージ編集 → 「Phase Area Editor」。プレイヤーの所・カメラの注視点に足す、動かす、回す、床に落とす → Save で CSV に書く。箱は黄、プレイヤーが中にいると赤。
- Unity(`TutorialStageTool`)で書き出し直すと上書きされるので、ゲームで足したエリアは Unity 側にも足すか、書き出しの後に足し直す。

---

## 3. 敵の配置 `Enemies/Enemies〜.csv`

```
#type,posX,posY,posZ,rotYDeg,phase,initialState,groupId,route
Swordman,3150,500,4350,0,1,Watch,T1,
```
| 列 | 意味 |
|---|---|
| type | `Swordman` / `Gunner` / `Bazooka` / `BossEnemyPirateR0` / `BossEnemyPirateR1` / `BossEnemyKingmech` |
| pos・rotYDeg | 足元の位置・向き(0で+Z) |
| phase | **このフェーズが始まったら出る** |
| initialState | `Idle`(すぐ戦う) / `Watch`(立って見張る) / `Patrol`(route を回る) |
| groupId | 同じグループは1体が気づくと全員気づく。遷移表の AllDead の param にも使う |
| route | `x:y:z:待ち|x:y:z:待ち|…`(空なら巡回しない) |

Unity の `EnemySpawnExporter`(チュートリアルは `TutorialStageTool` の書き出し)で作る。手で書き換えてもよい。

---

## 4. 扉 `Gates/Stage〜.csv`

```
#name,model,posX,posY,posZ,rotYDeg,closePhase,openPhase,delayFrame,moveFrame,moveX,moveY,moveZ,scaleX,scaleY,scaleZ,colOffsetX,colOffsetY,colOffsetZ,colHalfX,colHalfY,colHalfZ[,sizeX,sizeY,sizeZ]
TutShaft_Shutter,Tutorial/Gate_TutShaft_Shutter,-1850,419.96,3730.99,180,0,4,30,50,0,0,0,1,0.04,1,0,430.04,0,87.17,750,30
```
| 列 | 意味 |
|---|---|
| name | 名前(コードでは使っていない) |
| model | `data/Stage/Gates/` からのモデル名(.mv1 なし)。**空なら当たり判定だけ**(見えない壁) |
| pos・rotYDeg | モデルの原点・向き |
| closePhase / openPhase | **`closePhase <= 今のフェーズ < openPhase` の間だけ閉まる**。フェーズ -1(終わり)なら開く。いつも閉じておく塀は `0,99999` |
| delayFrame | フェーズが変わってから動き出すまで |
| moveFrame | 開く・閉まるのにかかるフレーム |
| move | 開いたときの移動(扉の向き基準)。引き戸はここ |
| scale | 開いたときの大きさの倍率。シャッターは Y を 0.04 にして巻き上げる |
| colOffset / colHalf | 当たり判定の箱の中心(原点から・扉の向き基準)と半分の大きさ。colHalfX=0 で当たり判定なし |
| size(省略可) | 閉じているときの大きさ(省略で1) |

- 当たり判定は開き始めたらすぐ消え、閉まるときは動き出したら出る。カメラ用の箱も自動で作る。ランプ(自発光が赤いマテリアル)は閉=赤の明滅、開=緑。
- **大小で比べているので、フェーズの番号は「進むほど大きい」前提**。
- チュートリアルの扉は Unity の `GateAssetTool.ExportTutorialGates` で書き出す(シャッターの表は向き0で -Z 側。プレイヤーが来る側に表を向ける)。今は
  - `TutRoomExit`(倉庫の裏口): `0,2` → T1 を倒すと開く
  - `TutShaft`(塔の縦穴): `0,4` → T3 を倒すと開く
  - `_Static` / `_SideR` はまわりの塀(`0,99999`)

---

## 5. チュートリアルの中身 `data/Tutorial/Tutorial.csv`

**Shift-JIS・CRLF で保存する**(ゲームの文字は Shift-JIS。UTF-8 にすると文字化けする)。

```
#id,page,type,file,title,text
Move,0,Image,move_0.png,移動,左スティックで移動します。
Move,1,Image,move_1.png,ダッシュ,移動中にRBを押し続けるとダッシュします。
Attack,0,Image,attack_0.png,攻撃,Xで弱攻撃、Yで強攻撃を出します。
```
| 列 | 意味 |
|---|---|
| id | 遷移表の eventParam と同じ名前 |
| page | ページ番号(**今は使っていない。上から書いた順に出る**) |
| type | `Image` / `Movie`(**今は Movie も LoadGraph で読むだけ。動画の再生はまだ作っていない**) |
| file | `data/Tutorial/` からの画像のパス。枠は 640×360 に引き伸ばして描く |
| title | 見出し |
| text | 説明 |

- 1行=1ページ。同じ id の行を上から集めて、A/→ で次、← で前、最後のページの A か B で閉じる。
- **半角の `,` は使えない**(列の区切り)。全角の「、」を使う。
- **text を空にするとその行は読み飛ばされる**(最後の空の列が消えて列が足りなくなるため)。
- 改行は入れられない(1行の説明)。
- 遷移表に書いた id が Tutorial.csv に無いと、開いたときに assert で止まる。

---

## 足し方

### A. チュートリアルを1つ足す(今あるフェーズの変わり目で出す)

1. 画像を `data/Tutorial/` に置く(640×360)。
2. `Tutorial.csv` に行を足す(Shift-JIS で保存)。
   ```
   WallKick,0,Image,wallkick_0.png,壁キック,(説明。半角の,は使わない)
   ```
3. 遷移表で、出したいフェーズに**進む行**の event を `Tutorial`、eventParam を id、eventDelay を待つフレームにする。
   ```
   0,Start,,1,Tutorial,WallKick,60     ← 始まって60F後(登場演出の後にしたいなら長めに)
   ```

### B. 「この場所に来たら出す」チュートリアルを足す(フェーズを1つはさむ)

チュートリアルは「フェーズが変わった時」にしか出せないので、場所で出したいときは **EnterArea で進む行(=新しいフェーズ)を1つはさむ**。

1. ゲームのステージ編集でエリアを足して Save(または CSV に手で書く)。
2. 遷移表に EnterArea の行をはさみ、**後ろのフェーズの番号を全部ずらす**。
3. ずらした番号に合わせて、**敵の phase 列・扉の closePhase/openPhase・チェックポイントの phase** も直す。

番号をずらす量を減らすコツ:
- 前のフェーズで出した敵は、グループ名の AllDead なら後のフェーズからでも待てる。なので「敵を出すフェーズ」と「倒すのを待つフェーズ」が違ってもよい。
- 番号は連番でなくてもよい(遷移は from→to、扉は大小で比べるだけ)。これから何度もはさむなら、10, 20, 30… のように**飛ばして付け直しておく**と、間に 11, 12 を入れても他の CSV を直さずに済む。(リスポーン・ボス・扉の比べ方はどれも「大きいほど後」しか見ていない)

### C. 例: チュートリアルのステージに教える順に出す(案)

教える順番: ①壁キック → ②壁走り → ③暗殺 → ④連続壁走り・空中暗殺 → ⑤戦闘 → ⑥長い縦穴。
10 飛ばしにした場合(エリア `Area_WallRun`・`Area_Neon` は新しく足す想定。名前は仮):

```
#from,condition,param,to,event,eventParam,eventDelay
0,Start,,10,Tutorial,WallKick,60
10,EnterArea,Area_WallRun,20,Tutorial,WallRun,0
20,EnterArea,Area_Assassin,30,Tutorial,Assassin,0
30,AllDead,T1,40,None,,
40,EnterArea,Area_Neon,50,Tutorial,AirAssassin,0
50,AllDead,T2,60,Tutorial,Battle,30
60,AllDead,T3,70,Tutorial,Shaft,30
70,EnterArea,Area_Goal,-1,GameClear,,
```
合わせて直すもの:
- `Enemies006.csv`: T1 の phase を `10`(最初から倉庫にいる)、T2 を `40`、T3 を `60`。
  (T3 を中庭に入る前から見せたいなら 40 にして、AllDead T3 で待つ)
- `Gates/Stage006.csv`: `TutRoomExit_Shutter` の openPhase を `40`、`TutShaft_Shutter` を `70`。
  (Unity の `GateAssetTool` の表も同じ値にしておかないと、書き出し直したときに戻る)
- `Area_Assassin` は今、倉庫の手前の通路にある。見張りの真後ろで出すと近すぎるので、位置は遊んで決める。
- チェックポイントを置くなら、`Checkpoints/Stage006.csv` の phase も同じ番号で。

### D. 新しい条件・イベントを足したいとき(コード)

- 条件: `PhaseConditionType`(`Stage/Phase/PhaseFlowData.h`)に足す → `DataManager::StringToPhaseCondition` に文字を足す → `PhaseManager::IsConditionFulfilled` の switch に判定を足す。数値の param を使うなら `DataManager::LoadPhaseFlow` の `intParam` の所にも足す。
  - たとえば「壁キックをした」「暗殺した」で進めたいなら、ResultRecorder などの回数をフェーズの頭からの差で見る(KillCount と同じ形)。
- イベント: `PhaseEvent` に足す → `StringToPhaseEvent` → `PhaseManager::ChangePhase` の switch。
- **知らない文字の行は黙って読み飛ばされる**(Start の行が飛ばされると assert)。綴りに注意。

---

## まだ無いもの・制限(続きを作るときに当たりそうな所)

- 動画のページ(`type=Movie`)の再生。設計は `2026_winter/CLAUDE.md` の 11/12 の欄にある。
- page 列での並べ替え(今は書いた順)。
- 1つのフェーズで2つのチュートリアルを出す(頼みが1つだけ)。今は同じ id に複数ページで書けば足りる。
- 止めずに出すヒント(「Yで暗殺」を出したまま遊ばせる)。設計メモでは UIBase の UI として別に作る予定。
- チュートリアルのステージのチェックポイント。
- ジャンプはまだどこでも教えていない(11/21 のメモ)。
