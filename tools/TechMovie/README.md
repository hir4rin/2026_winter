# 技術解説動画を作るスクリプト

台本は `進捗/技術解説動画/`、出力は `Videos\技術解説動画\`(動画はリポジトリに入れない)。

- `parts.html`: 字幕・図(`#cap-a1` のように開くと1枚ずつ見られる)。文言は `caps`・`splits` を直す
- `make_tech.py`: 素材・字幕・SE・BGM をつなぐ。カット表は `S1`〜`S3`。章の扉の長さは `CHAP`、その前に止める長さは `HOLD`、扉の文言は `parts.html` の `chaps`。最後の説明の後の間は `REST`(止める)と `BREATH`(地の色だけ)、ロゴを斬った後の映像は `FIN`(曲136BPMの拍に合わせている)
  `python make_tech.py 1 素材の親フォルダ 出力.mp4 一時フォルダ`(1=手触り 2=カメラ 3=バトル設計。Blender の python で動く)
- `capture/`: 素材の撮影。**ゲームのコピーにだけ入れる**(本体には入れない)
  - `game_copy.patch`: コピーに入れた変更(12/29 のコードが元)。`TestDriver.h/.cpp` は `Main/` に置く
  - `-part=0〜6` で起動すると自動で操作して `Log/場面/0000.jpg` と `test.csv`・`se.csv` を出す(無音・非表示)。0〜2=①、3・4=②、5・6=③
  - part ごとに `run0`〜`run6` の実行フォルダを分ける(data の大半は元の data へのジャンクション。片付ける時は `rmdir` でリンクだけ外す。中身ごと消すと元の data が消える)

## サムネイル
`bash MakeThumb.sh` で `進捗/技術解説動画/サムネイル/01〜03_*.jpg`(1920x1080)を作る。文字・色・配置は `thumb/thumb.html`、枠の中のゲーム画面は `thumb/shot1〜3.png`、人物は `thumb/pose1〜3.png`(`tools/ModelShot` で撮った。shots.csv の形で 1 = `Combo_Attack_Air_06_01,14,30,-18,full,75,1`、2 = `Run_Fast_Combat_Loop_RM,0,30,-18,full,75,1`、3 = `Power_Attack_End,15.6,0,-18,full,75,1`)。
