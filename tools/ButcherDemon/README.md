# ButcherDemon

中ボス用の `data/Enemy/ButcherDemon/ButcherDemon.mv1` を作る手順とツール。元は Unity Asset Store の「3D Butcher Demon Character」(Garshasp)。

1. Unity(`ninja_motion`)の `Tools > Butcher Demon > 1. Setup Humanoid`(済み)。自動の割り当ては頭の骨を右目にするので、頭 = `DEF-spine.006` に直している
2. `Tools > Butcher Demon > 2. Export FBX` → `Library/ButcherDemonExport/ButcherDemon.fbx`(約73MB。アニメは `BossAnim.controller` ＋ 打ち上げ・空中落下 ＋ Kingmech の31個。外す物は `ButcherDemonTool.cs` の `MechSkip`)
3. `DxLibModelViewer_64bit.exe` のコピー(`Setting.ini` の `LoadAndSave=1`)に FBX を渡して mv1 にする。2つ作って比べる。バイトが違っても、`posedump` の骨の位置が Unity と合えばよい
4. `build_mv1.exe 元のmv1 テクスチャ.png 出力フォルダ 確認用のフォルダ` でテクスチャを貼る。`log.txt` の `bad=0` を見る
   - テクスチャは BaseColor のアルファを捨てた 24bit の PNG にして渡す(アルファに0の所がある)

- `animcheck.exe ログ モデル 腰の骨 右手の骨`: 最後の1コマで手が飛ぶ量と、一番低い骨
- `posedump.exe 出力.csv モデル 間隔`: 全アニメの骨の位置
- ビルドは `build.bat 名前`。`preview.png`・`preview_kingmech.png`(Kingmech のアニメ)は撮った画像

## 石のハンマー(`StoneHammer.mv1`)

- 技の3つは、書き出しのときに `ButcherDemonTool.FixHammer` で右腕と手首を直す(ハンマーが床に埋まるコマだけ)。対象は `HammerFixClips`。`SkinnedAnimFbxExporter.AfterSample` に入れて呼んでいる
- `hammer.exe 頂点.txt テクスチャ.png 体.mv1 出力フォルダ 比べる位置.txt ログ`: 頂点は Unity で `Idle3` の0コマ目に持たせたときの位置(腰の XZ から見て、cm、X・Z の符号を逆に)。1行目に頂点数と三角形数、次に `位置 法線 UV(Vは1-v)`、最後に三角形の番号
- 比べる位置は `アニメ名|コマ|頂点0の位置 真ん中の番号の頂点の位置`。ログの `worst` がずれ(0.29cm だった)
- テクスチャは `T_StoneGolem_Weapon_Albedo_Skin1.tga`(4096)を1024の 24bit PNG にしたもの
- `holdshot.exe 体.mv1 ハンマー.mv1 出力.png アニメ名 コマ×6`: 持たせて撮る(`preview_hammer.png`)。同時に2つ起動すると失敗する

## 息をする待機(`Butcher_Idle`)

- Unity の `Tools > Butcher Demon > 1.5. Make Idle`(`ButcherDemonTool.MakeIdle`)で `Assets/EnemyAnim/Butcher_Idle.anim` を作る。`Idle3` に、息(背骨→肩→腕へ遅れて伝わる)・体の重さの移動・首振りを足した160コマのループ。骨ごとの角度と遅れは `BreathBones`。作った .anim は Animation ウィンドウで直せるが、Make Idle をもう一度実行すると上書きされる
- 入れ方: `2. Export FBX` → ビューアで mv1 → `tools/PlayerAnim/animmerge.exe 今のmv1 新しいmv1 出力 ログ` → `tools/EnemyAnim/animcmp.exe` でほかのアニメが変わっていないか見る(1/3 は最大 0.054cm)。テクスチャを貼り直さなくてよい。バッチは `ButcherDemonTool.MakeIdleAndExport`
- `idlecheck.exe ログ モデル 出力.png`: `Idle3` と並べて、骨の動く幅・つなぎ目のずれを見る
