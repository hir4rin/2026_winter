# loading_mock_src.html に画像を埋め込んで loading_mock.html を作る(ステージの画像は 960x540 に縮める)
Add-Type -AssemblyName System.Drawing
$ui = (Resolve-Path "$PSScriptRoot\..\..\2026_winter\data\UI").Path
function Get-Jpeg([string]$path, [int]$w, [int]$h) {
  $src = [System.Drawing.Image]::FromFile($path)
  $bmp = New-Object System.Drawing.Bitmap $w, $h
  $g = [System.Drawing.Graphics]::FromImage($bmp)
  $g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
  $g.DrawImage($src, 0, 0, $w, $h)
  $g.Dispose(); $src.Dispose()
  $codec = [System.Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() | Where-Object { $_.MimeType -eq "image/jpeg" }
  $ep = New-Object System.Drawing.Imaging.EncoderParameters 1
  $ep.Param[0] = New-Object System.Drawing.Imaging.EncoderParameter ([System.Drawing.Imaging.Encoder]::Quality), 80L
  $ms = New-Object System.IO.MemoryStream
  $bmp.Save($ms, $codec, $ep); $bmp.Dispose()
  return "data:image/jpeg;base64," + [Convert]::ToBase64String($ms.ToArray())
}
function Get-Png([string]$path, [int]$w) {
  $src = [System.Drawing.Image]::FromFile($path)
  $h = [int]($src.Height * $w / $src.Width)
  $bmp = New-Object System.Drawing.Bitmap $w, $h
  $g = [System.Drawing.Graphics]::FromImage($bmp)
  $g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
  $g.DrawImage($src, 0, 0, $w, $h)
  $g.Dispose(); $src.Dispose()
  $ms = New-Object System.IO.MemoryStream
  $bmp.Save($ms, [System.Drawing.Imaging.ImageFormat]::Png); $bmp.Dispose()
  return "data:image/png;base64," + [Convert]::ToBase64String($ms.ToArray())
}
function Get-Raw([string]$path) { return "data:image/png;base64," + [Convert]::ToBase64String([IO.File]::ReadAllBytes($path)) }

$src = [IO.File]::ReadAllText("$PSScriptRoot\loading_mock_src.html", [Text.Encoding]::UTF8)
foreach ($n in 2, 3, 4, 5) { $src = $src.Replace("__STAGE${n}__", (Get-Jpeg "$ui\StageSelect\stage$n.jpg" 960 540)) }
$src = $src.Replace("__LOGO__", (Get-Png "$ui\Title\logo.png" 480))
foreach ($b in "LB", "X", "Y", "RT", "LT", "A", "B") { $src = $src.Replace("__BTN_${b}__", (Get-Raw "$ui\button\$b.png")) }
[IO.File]::WriteAllText("$PSScriptRoot\loading_mock.html", $src, (New-Object System.Text.UTF8Encoding $false))
