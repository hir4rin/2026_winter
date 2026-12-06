# タイトルの画面から PRESS A BUTTON を消して背景にする
param([string]$Src = "$PSScriptRoot\..\..\進捗\img\TitleScene_final.png", [string]$Out = "$PSScriptRoot\bg_title.jpg")
Add-Type -AssemblyName System.Drawing
$bmp = New-Object System.Drawing.Bitmap $Src
$y0 = 638; $y1 = 682
for ($x = 296; $x -lt 760; $x++) {
  $a = $bmp.GetPixel($x, $y0); $b = $bmp.GetPixel($x, $y1)
  for ($y = $y0 + 1; $y -lt $y1; $y++) {
    $t = ($y - $y0) / ($y1 - $y0)
    if ($x -ge 712) {
      $p = $bmp.GetPixel($x, $y)
      $lum = ($p.R + $p.G + $p.B) / 3
      if ($lum -lt 150) { continue }
    }
    $r = [int]($a.R + ($b.R - $a.R) * $t); $g = [int]($a.G + ($b.G - $a.G) * $t); $bl = [int]($a.B + ($b.B - $a.B) * $t)
    $bmp.SetPixel($x, $y, [System.Drawing.Color]::FromArgb($r, $g, $bl))
  }
}
$codec = [System.Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() | Where-Object { $_.MimeType -eq 'image/jpeg' }
$ep = New-Object System.Drawing.Imaging.EncoderParameters 1
$ep.Param[0] = New-Object System.Drawing.Imaging.EncoderParameter ([System.Drawing.Imaging.Encoder]::Quality), 88L
$bmp.Save($Out, $codec, $ep)
$bmp.Dispose()
