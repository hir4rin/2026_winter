# IconMock

ゲームのアイコンの案(L タイトルロゴ / H 横顔 / B 全身)。`icon_mock.html` をブラウザで開く。

ロゴは `2026_winter/data/UI/Title/` の `logo`・`logo_back`・`logo_cut`・`logo_red`・`logo_steel` を `logo.png` の絵の範囲で同じく切り抜いて埋め込む(`MakeMock.ps1`)。斬った線は `logo_cut.csv`。プレビューは約2MBを超えると開けないので、画像は縮めてある。

- `#H3,R,rr,headLlo` = 案,向き(L/R),形(sq/rr/ci),撮り方(headL 真横 / headLlo 少し下から)
- `#sheet,L,sq,headL` で 256px の案を並べる(`MakeSheet.ps1` が Edge のヘッドレスで `sheet_all.png` に撮る)
- 編集は `icon_mock_src.html` を直して `MakeMock.ps1` で画像を埋め込む

## .ico にする(MakeIco.ps1)

`.\MakeIco.ps1 [案] [形] [出力]`。既定は L1・四角で `2026_winter/icon.ico`(ゲームの exe に入る)。`icon_mock.html#export,L1,sq` を Edge のヘッドレスで撮り、256・128・64・48・32・24・16px を切り出して PNG のまま .ico にまとめる(各サイズの PNG は `out/`)。

## 撮り方(profileshot.exe)

ビルドは `build.bat`。`2026_winter/data` で実行する。正投影で、黒と白の背景で2回撮って透明度を出す。目と頭の画面の位置を同じ名前の `.txt` に書く。

```
profileshot.exe 出力 Player03.mv1 Player_Weapon\katana_blend.mv1 名前 アニメ 時間 向き(度) head/bust/body 刀(0/1) 上下(度) 首X 首Y 首Z
profileshot.exe 出力 Player03.mv1 Player_Weapon\katana_blend.mv1 list   (アニメ・フレームの一覧 anims.txt)
```

- モデルの正面は向き 180。首は `head` のフレームに回転を足す(Z を + で顔が上がる、X を − でカメラの方を向く)
- 横顔 `u2` = `Idle 0 125 bust 0 0 0 0 32`、少し下から `u7` = `Idle 0 125 bust 0 -10 0 0 25`
- 全身 `body_0/4/6/7/8/11` = 向き 90・刀あり。`Ninja_Idle_Standing_SwordDrawn 0` / `Combo_Attack_01_01 18` / `Execution_01 20` / `Boss_LeapSlash 30` / `Attack_Up_Floor_To_Air_02 14` / `Dash_Air_Attack 8`
