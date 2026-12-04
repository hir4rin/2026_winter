# stage_select_mock.html を Edge のヘッドレスで撮って並べる。例: .\MakeSheet.ps1 -Shots "N,3","A,3","B,3","C,3","D,3" -Out sheet_all.png
param([string[]]$Shots = @("N,3", "A,3", "B,3", "C,3", "D,3", "A,0"), [string]$Out = "sheet_all.png", [int]$Cols = 2)
Add-Type -AssemblyName System.Drawing
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$edge = "C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe"
$tmp = Join-Path $env:TEMP "stage_select_shot"
New-Item -ItemType Directory -Force $tmp | Out-Null
$url = "file:///" + ((Join-Path $here "stage_select_mock.html") -replace "\\", "/")
$pngs = @()
foreach ($s in $Shots) {
  $png = Join-Path $tmp (($s -replace ",", "_") + ".png")
  if (Test-Path $png) { Remove-Item $png }
  $argList = @("--headless=new", "--disable-gpu", "--hide-scrollbars", "--force-device-scale-factor=1",
    "--user-data-dir=$tmp\edge", "--window-size=1280,720", "--virtual-time-budget=3000",
    "--screenshot=$png", "`"$url#$s,slash,shot`"")
  Start-Process -FilePath $edge -ArgumentList $argList -Wait -WindowStyle Hidden
  $pngs += $png
}
$w = 640; $h = 360
$rows = [math]::Ceiling($pngs.Count / $Cols)
$bmp = New-Object Drawing.Bitmap ($w * $Cols), ($h * $rows)
$g = [Drawing.Graphics]::FromImage($bmp)
$g.InterpolationMode = 'HighQualityBicubic'
$font = New-Object Drawing.Font "Yu Gothic", 16, ([Drawing.FontStyle]::Bold)
for ($i = 0; $i -lt $pngs.Count; $i++) {
  $x = ($i % $Cols) * $w; $y = [math]::Floor($i / $Cols) * $h
  $im = [Drawing.Image]::FromFile($pngs[$i])
  $g.DrawImage($im, $x, $y, $w, $h)
  $g.DrawString($Shots[$i], $font, [Drawing.Brushes]::Yellow, $x + 6, $y + 4)
  $im.Dispose()
}
$bmp.Save((Join-Path $here $Out), [Drawing.Imaging.ImageFormat]::Png)
"saved $Out"
