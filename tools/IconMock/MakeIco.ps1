# icon_mock.html の案を .ico にする(256・128・64・48・32・24・16px、中身は PNG)
# .\MakeIco.ps1 [案] [形 sq/rr/ci] [出力]   既定はゲームの 2026_winter\icon.ico に L1
param([string]$Id = "L1", [string]$Shape = "sq", [string]$Out = "")
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
if ($Out -eq "") { $Out = Join-Path $here "..\..\2026_winter\icon.ico" }
$sizes = 256, 128, 64, 48, 32, 24, 16
$edge = "C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe"
$url = "file:///" + ($here -replace '\\', '/') + "/icon_mock.html#export,$Id,$Shape"
$shot = Join-Path $here "out\_export.png"
New-Item -ItemType Directory -Force (Join-Path $here "out") | Out-Null
Start-Process -Wait -FilePath $edge -ArgumentList @("--headless=new", "--disable-gpu", "--hide-scrollbars", "--force-device-scale-factor=1", "--window-size=800,300", "--virtual-time-budget=4000", "--screenshot=$shot", $url)

Add-Type -AssemblyName System.Drawing
$src = [System.Drawing.Bitmap]::FromFile($shot)
$pngs = @()
$x = 0
foreach ($s in $sizes) {
  $bmp = New-Object System.Drawing.Bitmap $s, $s, ([System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
  $g = [System.Drawing.Graphics]::FromImage($bmp)
  $g.DrawImage($src, (New-Object System.Drawing.Rectangle 0, 0, $s, $s), $x, 0, $s, $s, "Pixel")
  $g.Dispose()
  $bmp.Save((Join-Path $here "out\icon_$s.png"), [System.Drawing.Imaging.ImageFormat]::Png)
  $ms = New-Object System.IO.MemoryStream
  $bmp.Save($ms, [System.Drawing.Imaging.ImageFormat]::Png)
  $pngs += , $ms.ToArray()
  $bmp.Dispose()
  $x += $s
}
$src.Dispose()

# ICO: ヘッダ6 + 項目16×枚数 + PNG
$fs = [System.IO.File]::Create((Resolve-Path -LiteralPath (Split-Path $Out)).Path + "\" + (Split-Path $Out -Leaf))
$w = New-Object System.IO.BinaryWriter $fs
$w.Write([UInt16]0); $w.Write([UInt16]1); $w.Write([UInt16]$sizes.Count)
$offset = 6 + 16 * $sizes.Count
for ($i = 0; $i -lt $sizes.Count; $i++) {
  $s = $sizes[$i]; $b = 0
  if ($s -lt 256) { $b = $s }
  $w.Write([byte]$b); $w.Write([byte]$b); $w.Write([byte]0); $w.Write([byte]0)
  $w.Write([UInt16]1); $w.Write([UInt16]32)
  $w.Write([UInt32]$pngs[$i].Length); $w.Write([UInt32]$offset)
  $offset += $pngs[$i].Length
}
foreach ($p in $pngs) { $w.Write($p) }
$w.Close()
"{0} ({1:N0} KB)" -f (Resolve-Path $Out), ((Get-Item $Out).Length / 1KB)
