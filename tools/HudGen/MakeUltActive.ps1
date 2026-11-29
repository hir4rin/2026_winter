# 必殺技を発動している間の必殺技ゲージの画像を作る
#  - 赤い版: UltGaugeColor / hud_ultglow / hud_spark / UltGaugeBase を色相を回して赤くする(モックの CSS の hue-rotate(140deg) saturate(1.6) と同じ計算)
#  - hud_ultswirl.png: 輪の外を回る血の渦の筋1本
# 使い方: powershell -ExecutionPolicy Bypass -File MakeUltActive.ps1
param(
	[string]$HudDir = "$PSScriptRoot\..\..\2026_winter\data\UI\HUD",
	[double]$Hue = 140.0,
	[double]$Sat = 1.6
)
Add-Type -AssemblyName System.Drawing
$HudDir = (Resolve-Path $HudDir).Path

function Get-Matrix([double]$deg, [double]$s) {
	$c = [Math]::Cos($deg * [Math]::PI / 180.0); $n = [Math]::Sin($deg * [Math]::PI / 180.0)
	$h = @(
		@((0.213 + $c * 0.787 - $n * 0.213), (0.715 - $c * 0.715 - $n * 0.715), (0.072 - $c * 0.072 + $n * 0.928)),
		@((0.213 - $c * 0.213 + $n * 0.143), (0.715 + $c * 0.285 + $n * 0.140), (0.072 - $c * 0.072 - $n * 0.283)),
		@((0.213 - $c * 0.213 - $n * 0.787), (0.715 - $c * 0.715 + $n * 0.715), (0.072 + $c * 0.928 + $n * 0.072)))
	$t = @(
		@((0.213 + 0.787 * $s), (0.715 - 0.715 * $s), (0.072 - 0.072 * $s)),
		@((0.213 - 0.213 * $s), (0.715 + 0.285 * $s), (0.072 - 0.072 * $s)),
		@((0.213 - 0.213 * $s), (0.715 - 0.715 * $s), (0.072 + 0.928 * $s)))
	# 色相を回してから彩度(t * h)
	$m = New-Object 'double[,]' 3, 3
	for ($i = 0; $i -lt 3; $i++) { for ($j = 0; $j -lt 3; $j++) {
		$v = 0.0; for ($k = 0; $k -lt 3; $k++) { $v += $t[$i][$k] * $h[$k][$j] }; $m[$i, $j] = $v } }
	return , $m
}

function Convert-Red([string]$name, $m) {
	$src = Join-Path $HudDir "$name.png"
	$bmp = New-Object System.Drawing.Bitmap $src
	$w = $bmp.Width; $hgt = $bmp.Height
	$rect = New-Object System.Drawing.Rectangle 0, 0, $w, $hgt
	$data = $bmp.LockBits($rect, [System.Drawing.Imaging.ImageLockMode]::ReadWrite, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
	$bytes = New-Object byte[] ($data.Stride * $hgt)
	[System.Runtime.InteropServices.Marshal]::Copy($data.Scan0, $bytes, 0, $bytes.Length)
	for ($p = 0; $p -lt $bytes.Length; $p += 4) {
		$b = $bytes[$p]; $g = $bytes[$p + 1]; $r = $bytes[$p + 2]
		$nr = $m[0, 0] * $r + $m[0, 1] * $g + $m[0, 2] * $b
		$ng = $m[1, 0] * $r + $m[1, 1] * $g + $m[1, 2] * $b
		$nb = $m[2, 0] * $r + $m[2, 1] * $g + $m[2, 2] * $b
		$bytes[$p + 2] = [byte][Math]::Min(255.0, [Math]::Max(0.0, $nr))
		$bytes[$p + 1] = [byte][Math]::Min(255.0, [Math]::Max(0.0, $ng))
		$bytes[$p] = [byte][Math]::Min(255.0, [Math]::Max(0.0, $nb))
	}
	[System.Runtime.InteropServices.Marshal]::Copy($bytes, 0, $data.Scan0, $bytes.Length)
	$bmp.UnlockBits($data)
	$dst = Join-Path $HudDir "${name}_red.png"
	$bmp.Save($dst, [System.Drawing.Imaging.ImageFormat]::Png)
	$bmp.Dispose()
	"$dst"
}

$m = Get-Matrix $Hue $Sat
foreach ($n in @("UltGaugeColor", "hud_ultglow", "hud_spark", "UltGaugeBase")) { Convert-Red $n $m }

# 血の渦の筋: 中心(120,120)のまわり、半径84・角度0〜1ラジアンの弧。両端が薄く、太さはガウス
$S = 240; $C = 120.0; $R = 84.0; $Len = 1.0; $Sigma = 4.0
$bmp = New-Object System.Drawing.Bitmap $S, $S, ([System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
$rect = New-Object System.Drawing.Rectangle 0, 0, $S, $S
$data = $bmp.LockBits($rect, [System.Drawing.Imaging.ImageLockMode]::WriteOnly, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
$bytes = New-Object byte[] ($data.Stride * $S)
for ($y = 0; $y -lt $S; $y++) {
	for ($x = 0; $x -lt $S; $x++) {
		$dx = $x + 0.5 - $C; $dy = $y + 0.5 - $C
		$a = [Math]::Atan2($dy, $dx); if ($a -lt 0) { $a += 2 * [Math]::PI }
		if ($a -gt $Len) { continue }
		$u = $a / $Len
		$d = [Math]::Sqrt($dx * $dx + $dy * $dy) - $R
		# 先へ行くほど外へふくらむ・細くなる
		$d -= 4.0 * $u
		$sg = $Sigma * (1.15 - 0.4 * $u)
		$al = [Math]::Sin([Math]::PI * $u) * [Math]::Exp(-($d * $d) / (2 * $sg * $sg))
		$al *= 0.75 + 0.25 * [Math]::Sin($u * 17.0 + $d * 0.6)
		$al = [Math]::Min(1.0, [Math]::Max(0.0, $al))
		$o = $y * $data.Stride + $x * 4
		$bytes[$o] = 30; $bytes[$o + 1] = 20; $bytes[$o + 2] = 200; $bytes[$o + 3] = [byte](255 * $al)
	}
}
[System.Runtime.InteropServices.Marshal]::Copy($bytes, 0, $data.Scan0, $bytes.Length)
$bmp.UnlockBits($data)
$dst = Join-Path $HudDir "hud_ultswirl.png"
$bmp.Save($dst, [System.Drawing.Imaging.ImageFormat]::Png)
$bmp.Dispose()
"$dst"

# 白い光の点(燃える先・火の粉。色はゲームで付ける): 直径32、中心が濃いぼかし
$S = 32; $C = 16.0
$bmp = New-Object System.Drawing.Bitmap $S, $S, ([System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
$rect = New-Object System.Drawing.Rectangle 0, 0, $S, $S
$data = $bmp.LockBits($rect, [System.Drawing.Imaging.ImageLockMode]::WriteOnly, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
$bytes = New-Object byte[] ($data.Stride * $S)
for ($y = 0; $y -lt $S; $y++) {
	for ($x = 0; $x -lt $S; $x++) {
		$dx = ($x + 0.5 - $C) / $C; $dy = ($y + 0.5 - $C) / $C
		$r = [Math]::Sqrt($dx * $dx + $dy * $dy)
		$al = [Math]::Max(0.0, 1.0 - $r); $al = $al * $al
		$o = $y * $data.Stride + $x * 4
		$bytes[$o] = 255; $bytes[$o + 1] = 255; $bytes[$o + 2] = 255; $bytes[$o + 3] = [byte](255 * $al)
	}
}
[System.Runtime.InteropServices.Marshal]::Copy($bytes, 0, $data.Scan0, $bytes.Length)
$bmp.UnlockBits($data)
$dst = Join-Path $HudDir "hud_ultdot.png"
$bmp.Save($dst, [System.Drawing.Imaging.ImageFormat]::Png)
$bmp.Dispose()
"$dst"
