# モック用のステージの仮の画像(640x360 の jpg)を、今までに撮った画面から切り出して img/ に置く
Add-Type -AssemblyName System.Drawing
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$tools = Join-Path $here ".."
function Save-Crop($src, $dst, $x, $y, $w, $h) {
  $im = [Drawing.Image]::FromFile((Join-Path $tools $src))
  $bmp = New-Object Drawing.Bitmap 640, 360
  $g = [Drawing.Graphics]::FromImage($bmp)
  $g.InterpolationMode = 'HighQualityBicubic'
  $g.DrawImage($im, (New-Object Drawing.Rectangle 0, 0, 640, 360), (New-Object Drawing.Rectangle $x, $y, $w, $h), 'Pixel')
  $enc = [Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() | ? { $_.MimeType -eq 'image/jpeg' }
  $p = New-Object Drawing.Imaging.EncoderParameters 1
  $p.Param[0] = New-Object Drawing.Imaging.EncoderParameter ([Drawing.Imaging.Encoder]::Quality), 82L
  $bmp.Save((Join-Path $here "img\$dst"), $enc, $p)
  $g.Dispose(); $bmp.Dispose(); $im.Dispose()
}
# 列車: 撮影のコマ並び(4列×3段、1コマ 480x270)の2段目の右端(車内の敵)。左上のHPと文字を避ける
Save-Crop "TrainStage\lighting\after.png" "train.jpg" 1500 310 420 236
Save-Crop "LowHpMock\bg_game.jpg" "cyber.jpg" 0 0 978 550
# チュートリアル: 左上のHPを避けて少し寄せる
Save-Crop "LookNextMock\game_A_target.png" "tutorial.jpg" 160 120 1120 600
Save-Crop "TrainingMock\unity\06_plaza.png" "training.jpg" 0 0 1280 720
"done"
