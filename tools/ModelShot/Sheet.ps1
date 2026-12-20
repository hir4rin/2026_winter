# out/ の画像を白と暗い背景の上に並べた確認用の sheet.png を作る
Add-Type -AssemblyName System.Drawing
$dir = Split-Path -Parent $MyInvocation.MyCommand.Path
$names = Get-Content (Join-Path $dir "shots.csv") -Encoding UTF8 | Where-Object { $_ -and $_[0] -ne "#" } | ForEach-Object { $_.Split(",")[0] } | Where-Object { Test-Path (Join-Path $dir "out\$_.png") }
$names = @($names); $cols = 5; $cw = 360; $ch = 420
$bmp = New-Object System.Drawing.Bitmap ($cols * $cw), ([int][Math]::Ceiling($names.Count / $cols) * $ch)
$g = [System.Drawing.Graphics]::FromImage($bmp); $g.InterpolationMode = "HighQualityBicubic"
$font = New-Object System.Drawing.Font "Meiryo", 11
for ($i = 0; $i -lt $names.Count; $i++) {
	$x = ($i % $cols) * $cw; $y = [int][Math]::Floor($i / $cols) * $ch
	$bg = [System.Drawing.Color]::FromArgb(248, 243, 234); $fg = [System.Drawing.Brushes]::Black
	if ((($i % $cols) + [Math]::Floor($i / $cols)) % 2 -eq 1) { $bg = [System.Drawing.Color]::FromArgb(74, 59, 46); $fg = [System.Drawing.Brushes]::White }
	$b = New-Object System.Drawing.SolidBrush $bg; $g.FillRectangle($b, $x, $y, $cw, $ch)
	$img = [System.Drawing.Image]::FromFile((Join-Path $dir "out\$($names[$i]).png"))
	$s = [Math]::Min(($cw - 20) / $img.Width, ($ch - 45) / $img.Height)
	$w = [int]($img.Width * $s); $h = [int]($img.Height * $s)
	$g.DrawImage($img, [int]($x + ($cw - $w) / 2), [int]($y + 30 + ($ch - 45 - $h) / 2), $w, $h)
	$g.DrawString($names[$i], $font, $fg, $x + 6, $y + 4); $img.Dispose()
}
$bmp.Save((Join-Path $dir "sheet.png"))
