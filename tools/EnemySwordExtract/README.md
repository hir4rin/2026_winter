# EnemySwordExtract

敵(`data/Enemy/Enemy.mv1`)の剣だけを切り出して、骨なしの mv1(`data/Enemy/Part/Swordman/Sword.mv1`)にするツール。
ガードブレイクで敵の武器を奪う演出用。

## 作り方

```
build.bat extract
extract.exe ..\..\2026_winter\data\Enemy\Enemy.mv1 ..\..\2026_winter\data\Enemy\Part\Swordman
```

- 剣のメッシュはフレーム `Paladin_J_Nordstrom.001`(Enemy.mv1 はフレーム名が入れ替わっている)。骨 `mixamorig:Sword_joint`(右手の子)に100%ついている。
- 頂点は **Sword_joint の空間(回転だけ)・原点は Sword_joint(握り)**。228三角形。刃は -Z(約81)、柄頭は +Z(約20)。
- テクスチャは元と同じ相対パス(`sasakiPlayer.fbm/Meshy_AI_〜.png`)なので、出力先に `sasakiPlayer.fbm` があること。
- .x を書いて DxLib で読み直し、mv1 に保存して .x は消す。ログは出力先の `extract_log.txt`(範囲・回すときの中心)。

## ゲームでの置き方

```cpp
//敵の手に重ねる(敵の大きさも行列に入っている)
MV1SetMatrix(sword, MV1GetFrameLocalWorldMatrix(enemy, MV1SearchFrame(enemy, "mixamorig:Sword_joint")));
//敵の剣を消す
MV1SetMeshVisible(enemy, MV1GetFrameMesh(enemy, MV1SearchFrame(enemy, "Paladin_J_Nordstrom.001"), 0), FALSE);
```

- 剣の真ん中(回すときの中心)は `VGet(-6.104f, -0.666f, -30.365f)`(extract_log.txt)。

## 確かめる

`build.bat verify` → `verify.exe Enemy.mv1 Sword.mv1 出力フォルダ` で `verify_<アニメ>.png`(左=元のまま / 真ん中=元の剣を消して切り出した剣 / 右=切り出した剣だけ)。
`probe.exe Enemy.mv1 フレーム名 ログ` はフレーム・テクスチャ・メッシュがついてくる骨を調べる用。
