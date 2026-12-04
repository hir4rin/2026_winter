# ゲームで撮った画面(2026_winter/Log/shots/、-shot= で撮ったもの)を切り出して、ステージセレクトの画像 data/UI/StageSelect/stage番号.jpg にする
# 番号は StageType(0 テスト / 1 デモ / 2 列車 / 3 ステージ1 / 4 チュートリアル / 5 トレーニング)。パネルの画像の場所は約1.5:1
Add-Type -AssemblyName System.Drawing
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$game = Join-Path $here "..\..\2026_winter"
$outDir = Join-Path $game "data\UI\StageSelect"
New-Item -ItemType Directory -Force $outDir | Out-Null
$hud = @(330, 100, 930, 620)   # 左上のHPと左下のボタンを避ける
$full = @(102, 0, 1076, 720)   # HUD の無い画面は真ん中を切る
$list = @(
  @("Log\shots\ss2_test\f00220.png", $hud),
  @("Log\shots\ss2_demo0\f00100.png", $hud),
  @("Log\shots\ss2_train\f00040.png", $hud),
  @("Log\shots\ss_cyber2\f00120.png", $full),
  @("Log\shots\ss2_tut\f00230.png", $full),
  @("Log\shots\ss2_training\f00100.png", $hud)
)
$enc = [Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() | ? { $_.MimeType -eq 'image/jpeg' }
$p = New-Object Drawing.Imaging.EncoderParameters 1
$p.Param[0] = New-Object Drawing.Imaging.EncoderParameter ([Drawing.Imaging.Encoder]::Quality), 90L
for ($i = 0; $i -lt $list.Count; $i++) {
  $src = Join-Path $game $list[$i][0]
  $r = $list[$i][1]
  $im = [Drawing.Image]::FromFile($src)
  $bmp = New-Object Drawing.Bitmap $r[2], $r[3]
  $g = [Drawing.Graphics]::FromImage($bmp)
  $g.DrawImage($im, (New-Object Drawing.Rectangle 0, 0, $r[2], $r[3]), (New-Object Drawing.Rectangle $r[0], $r[1], $r[2], $r[3]), 'Pixel')
  $bmp.Save((Join-Path $outDir "stage$i.jpg"), $enc, $p)
  $g.Dispose(); $bmp.Dispose(); $im.Dispose()
}
"done"
