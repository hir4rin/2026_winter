# LT・RT のボタン画像を、LB・A・B と同じ赤黒のドット絵で作る
# 64px で描いて 2倍(最近傍)で 128px にする。押す側(下)の縁を黒く太くする
param([string]$OutDir = "$PSScriptRoot\..\..\2026_winter\data\UI\button")
Add-Type -AssemblyName System.Drawing

$N = 64
$red   = [System.Drawing.Color]::FromArgb(255, 255, 75, 75)
$dark  = [System.Drawing.Color]::FromArgb(255, 188, 55, 55)
$black = [System.Drawing.Color]::FromArgb(255, 0, 0, 0)

# 文字(太さ2px・高さ10px)
$glyph = @{
	'L' = @('11....','11....','11....','11....','11....','11....','11....','11....','111111','111111')
	'T' = @('111111','111111','..11..','..11..','..11..','..11..','..11..','..11..','..11..','..11..')
	'R' = @('11111.','111111','11..11','11..11','111111','11111.','11.11.','11..11','11..11','11..11')
}

function Test-Inside([int]$x, [int]$y, [bool]$isLeft) {
	$l = 6; $r = 57; $t = 10; $b = 53
	if ($x -lt $l -or $x -gt $r -or $y -lt $t -or $y -gt $b) { return $false }
	# 角の丸み: 上2つと内側の下は小さく、外側の下を大きく(トリガーの形)
	$corners = @(
		@($l, $t, 7), @($r, $t, 7),
		@($l, $b, $(if ($isLeft) { 20 } else { 7 })),
		@($r, $b, $(if ($isLeft) { 7 } else { 20 }))
	)
	foreach ($c in $corners) {
		$cx = $c[0]; $cy = $c[1]; $rad = $c[2]
		$ox = if ($cx -eq $l) { $l + $rad } else { $r - $rad }
		$oy = if ($cy -eq $t) { $t + $rad } else { $b - $rad }
		$inX = if ($cx -eq $l) { $x -lt $ox } else { $x -gt $ox }
		$inY = if ($cy -eq $t) { $y -lt $oy } else { $y -gt $oy }
		if ($inX -and $inY) {
			$dx = $x - $ox; $dy = $y - $oy
			if ($dx * $dx + $dy * $dy -gt ($rad + 0.3) * ($rad + 0.3)) { return $false }
		}
	}
	return $true
}

function Make([string]$text, [bool]$isLeft, [string]$path) {
	$px = New-Object 'int[,]' $N, $N   # 0 透明 / 1 赤 / 2 暗い赤 / 3 黒
	for ($y = 0; $y -lt $N; $y++) { for ($x = 0; $x -lt $N; $x++) {
		if (-not (Test-Inside $x $y $isLeft)) { continue }
		$edge = -not ((Test-Inside ($x-2) $y $isLeft) -and (Test-Inside ($x+2) $y $isLeft) -and (Test-Inside $x ($y-2) $isLeft) -and (Test-Inside $x ($y+2) $isLeft) -and (Test-Inside ($x-1) ($y-1) $isLeft) -and (Test-Inside ($x+1) ($y-1) $isLeft) -and (Test-Inside ($x-1) ($y+1) $isLeft) -and (Test-Inside ($x+1) ($y+1) $isLeft))
		$bottom = -not (Test-Inside $x ($y+5) $isLeft)
		if ($edge -or $bottom) { $px[$x,$y] = 3 }
		elseif (-not (Test-Inside $x ($y+8) $isLeft)) { $px[$x,$y] = 2 }
		else { $px[$x,$y] = 1 }
	} }
	# 文字(2文字・間1px)を真ん中に。下の黒い縁の分だけ少し上に
	$w = (6 * 2 + 2) * 2; $sx = [int](($N - $w) / 2); $sy = 18
	for ($i = 0; $i -lt 2; $i++) {
		$g = $glyph[[string]$text[$i]]
		for ($gy = 0; $gy -lt 10; $gy++) { for ($gx = 0; $gx -lt 6; $gx++) {
			if ($g[$gy][$gx] -eq '1') { for ($d = 0; $d -lt 4; $d++) { $px[($sx + $i * 16 + $gx * 2 + ($d % 2)), ($sy + $gy * 2 + [int][Math]::Floor($d / 2))] = 3 } }
		} }
	}
	$bmp = New-Object System.Drawing.Bitmap 128, 128
	for ($y = 0; $y -lt $N; $y++) { for ($x = 0; $x -lt $N; $x++) {
		$c = switch ($px[$x,$y]) { 1 { $red } 2 { $dark } 3 { $black } default { $null } }
		if ($null -eq $c) { continue }
		for ($j = 0; $j -lt 2; $j++) { for ($k = 0; $k -lt 2; $k++) { $bmp.SetPixel($x*2+$k, $y*2+$j, $c) } }
	} }
	$bmp.Save($path, [System.Drawing.Imaging.ImageFormat]::Png)
	$bmp.Dispose()
	Write-Output $path
}

Make 'LT' $true  (Join-Path $OutDir 'LT.png')
Make 'RT' $false (Join-Path $OutDir 'RT.png')
