# 被弾の破片(細い三角)のテクスチャを作る
Add-Type -AssemblyName System.Drawing
$dir = Split-Path -Parent $MyInvocation.MyCommand.Path
$size = 64
$bmp = New-Object Drawing.Bitmap $size, $size
$g = [Drawing.Graphics]::FromImage($bmp)
$g.SmoothingMode = "AntiAlias"
$g.Clear([Drawing.Color]::FromArgb(0, 255, 255, 255))
$pts = [Drawing.PointF[]]@((New-Object Drawing.PointF 32, 2), (New-Object Drawing.PointF 41, 44), (New-Object Drawing.PointF 30, 62), (New-Object Drawing.PointF 24, 40))
$g.FillPolygon((New-Object Drawing.SolidBrush ([Drawing.Color]::White)), $pts)
$g.Dispose()
$out = Join-Path $dir "PlayerHit_v1\Texture\HitShard.png"
$bmp.Save($out, [Drawing.Imaging.ImageFormat]::Png)
"saved $out"
