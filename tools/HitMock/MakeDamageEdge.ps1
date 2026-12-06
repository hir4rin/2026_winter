# 被弾したときの画面の赤い縁(data/UI/HUD/damage_edge.png)を作る
# powershell -NoProfile -ExecutionPolicy Bypass -File MakeDamageEdge.ps1
Add-Type -AssemblyName System.Drawing
$W = 640; $H = 360
$out = Join-Path $PSScriptRoot "..\..\2026_winter\data\UI\HUD\damage_edge.png"
$bmp = New-Object System.Drawing.Bitmap $W, $H, ([System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
$rect = New-Object System.Drawing.Rectangle 0, 0, $W, $H
$data = $bmp.LockBits($rect, [System.Drawing.Imaging.ImageLockMode]::WriteOnly, $bmp.PixelFormat)
$buf = New-Object byte[] ($W * $H * 4)
$rnd = New-Object System.Random 7
# ゆるいムラ(角度ごとのゆらぎ)
$wob = New-Object double[] 64
for ($i = 0; $i -lt 64; $i++) { $wob[$i] = $rnd.NextDouble() }
for ($y = 0; $y -lt $H; $y++) {
  for ($x = 0; $x -lt $W; $x++) {
    $nx = ($x + 0.5) / $W * 2.0 - 1.0
    $ny = ($y + 0.5) / $H * 2.0 - 1.0
    # 角が濃くなりすぎない形(超楕円)
    $d = [Math]::Pow([Math]::Pow([Math]::Abs($nx), 3.0) + [Math]::Pow([Math]::Abs($ny), 3.0), 1.0 / 3.0)
    $ang = ([Math]::Atan2($ny, $nx) / (2.0 * [Math]::PI) + 0.5) * 64.0
    $i0 = [int][Math]::Floor($ang) % 64; $i1 = ($i0 + 1) % 64; $f = $ang - [Math]::Floor($ang)
    $wv = $wob[$i0] * (1.0 - $f) + $wob[$i1] * $f
    $t = ($d - (0.55 + 0.08 * $wv)) / 0.50
    if ($t -lt 0.0) { $t = 0.0 }
    if ($t -gt 1.0) { $t = 1.0 }
    $t = $t * $t * (3.0 - 2.0 * $t)
    $a = 0.85 * $t
    $r = 160.0 - 70.0 * $t; $g = 10.0 - 8.0 * $t; $b = 22.0 - 10.0 * $t
    $o = ($y * $W + $x) * 4
    $buf[$o] = [byte]$b; $buf[$o + 1] = [byte]$g; $buf[$o + 2] = [byte]$r; $buf[$o + 3] = [byte]([Math]::Round($a * 255.0))
  }
}
[System.Runtime.InteropServices.Marshal]::Copy($buf, 0, $data.Scan0, $buf.Length)
$bmp.UnlockBits($data)
$bmp.Save($out, [System.Drawing.Imaging.ImageFormat]::Png)
$bmp.Dispose()
Write-Output "saved $out"
