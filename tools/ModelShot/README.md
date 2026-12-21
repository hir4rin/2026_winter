# ModelShot

ポートフォリオ用に、ゲームのモデルを**背景が透明な PNG** で撮る DxLib ツール。プレイヤーは CharacterLook・SwordLook、敵は ModelShaderManager で、ゲームと同じシェーダーで描く(ゲームの `Render/` の cpp を直接ビルドに入れている)。光はカメラの左上から当てる(ステージの明かりは無し)。

## ふだんの使い方(画面を見ながら撮る)

**`モデル撮影.bat` をダブルクリック**(exe が無いPCでは最初にビルドする)。右の欄の上から順に、キャラ → ポーズ → 向き → 保存。

- 左ドラッグで回す、右ドラッグで動かす、ホイールで寄る、スペースで再生・止める
- 「画像を保存」で `out/キャラ_アニメ_番号.png`。「保存してコピー」なら PowerPoint で Ctrl+V で貼れる(クリップボードに PNG の形で入れる)
- 画面の端で切れていなければ、自動で大きく撮り直す(長い辺が約1900px)。切れていれば見えている所だけ
- 「武器だけ」: 刀・必殺技の刀・剣兵の剣・AK74・RPG7・ガトリング・剣兵の腕(盾つき)・銃兵の腕・敵の頭を単体で撮る(最初は30度傾けてある)。武器を足すのは `modelshot.cpp` の `kWeaponModels` と `viewer.h` の `Weapons()`。「傾き」はキャラにも使える
- 「左腕を切る」「頭を切る」(剣兵・銃兵・バズーカ兵): 部位破壊した姿。ゲームと同じく骨を縮めて消す
- 「髪の黒さ」: 0 でゲームと同じ色、大きいほど黒く・濃くなる(最初は 0.6)。髪(MAT_HAIR)だけ光を弱くし、重ねて描いて毛先の透けを減らす。ゲームの見た目は変わらない。`Shot.ps1` では 0.6 で撮る
- よく使うポーズのボタンは `viewer.h` の `Presets()`。画面のコードも `viewer.h`(ImGui はゲームの `imgui/` を使う)
- 操作の確認: `modelshot.exe test 画像.png` で決まった操作を流して画面を撮る(最後にコピーもするのでクリップボードが変わる)

## まとめて撮る(shots.csv)

```powershell
.\Shot.ps1                                        # shots.csv を全部撮る(out/名前.png、長い辺が約1900px)
.\Shot.ps1 player_slash                           # 1枚だけ
.\Shot.ps1 -Strip player Combo_Attack_01_01       # アニメを10コマ並べる(out/strip.png。左上の数字が時間)
.\Sheet.ps1                                       # 明るい地・暗い地に並べた確認用の sheet.png
```

- 撮る内容は `shots.csv` の1行が1枚: 名前, キャラ, アニメ名, 時間, 向き, 上下, 寄り, 画角, 明るさ
  - キャラ: `player` / `swordman` / `gunner` / `bazooka` / `kingmech`。`swordman:arm`・`gunner:arm+head` のように書くと部位破壊した姿。mv1 のパス(`data/...`)を書けば武器やステージの物も撮れる(アニメが無ければ `-`)
  - 向き: 0 が正面(度)。寄り: `full`(全体がいっぱいに入る) / `bust`(頭から胸)
- アニメの名前の一覧: `2026_winter` フォルダで `..\tools\ModelShot\modelshot.exe list player 出力.txt`
- ビルドは `cmd /c ".\build.bat"`(`build.bat` だけだと見つからないことがある)
- 透明度は、黒と白の背景で2回撮って差から出す。4096px で描いて半分に縮める
- `RPG7.mv1` は法線が全部裏返っている(ゲームでも光が当たらず黒い)。ツールでは光を逆から当てて補正している。調べるのは `modelshot.exe material モデル 出力.txt`
