# Effekseer で撮ったコマの並び(1コマ256px)を、全部のコマの絵がある範囲で切り抜いて 1コマ128px に作り直す
# 使い方: powershell -File MakeFxSheet.ps1   (fx_weak_sheet.png / fx_heavy_sheet.png → 〜_128.png)
Add-Type -AssemblyName System.Drawing
Set-Location $PSScriptRoot
$cfg = @(
  @{ name = "fx_weak_sheet";  cols = 6; n = 23; skip = 0; gain = 1.8 },
  @{ name = "fx_heavy_sheet"; cols = 5; n = 20; skip = 4; gain = 2.2 }   # 強の最初の4コマは大きな閃光なので範囲に入れない。gain=濃さを上げる倍率(元は加算で薄い)
)
$out = 128
foreach ($c in $cfg) {
  $src = [System.Drawing.Bitmap]::FromFile((Join-Path $PSScriptRoot "$($c.name).png"))
  $rect = New-Object System.Drawing.Rectangle(0, 0, $src.Width, $src.Height)
  $bd = $src.LockBits($rect, [System.Drawing.Imaging.ImageLockMode]::ReadOnly, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
  $bytes = New-Object byte[] ($bd.Stride * $src.Height)
  [System.Runtime.InteropServices.Marshal]::Copy($bd.Scan0, $bytes, 0, $bytes.Length)
  $src.UnlockBits($bd)
  # 全部のコマを重ねた絵の範囲
  $x0 = 256; $y0 = 256; $x1 = 0; $y1 = 0
  for ($i = $c.skip; $i -lt $c.n; $i++) {
    $cx = ($i % $c.cols) * 256; $cy = [math]::Floor($i / $c.cols) * 256
    for ($y = 0; $y -lt 256; $y += 2) {
      $row = ($cy + $y) * $bd.Stride
      for ($x = 0; $x -lt 256; $x += 2) {
        if ($bytes[$row + ($cx + $x) * 4 + 3] -gt 40) {
          if ($x -lt $x0) { $x0 = $x }; if ($x -gt $x1) { $x1 = $x }
          if ($y -lt $y0) { $y0 = $y }; if ($y -gt $y1) { $y1 = $y }
        }
      }
    }
  }
  $side = [math]::Max($x1 - $x0, $y1 - $y0) * 1.06
  $mx = ($x0 + $x1) / 2; $my = ($y0 + $y1) / 2
  $rows = [math]::Ceiling($c.n / $c.cols)
  $dst = New-Object System.Drawing.Bitmap(($c.cols * $out), ($rows * $out), [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
  $g = [System.Drawing.Graphics]::FromImage($dst)
  $g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
  $g.PixelOffsetMode = [System.Drawing.Drawing2D.PixelOffsetMode]::HighQuality
  $g.CompositingMode = [System.Drawing.Drawing2D.CompositingMode]::SourceCopy
  for ($i = 0; $i -lt $c.n; $i++) {
    $sx = ($i % $c.cols) * 256 + $mx - $side / 2; $sy = [math]::Floor($i / $c.cols) * 256 + $my - $side / 2
    $dr = New-Object System.Drawing.RectangleF((($i % $c.cols) * $out), ([math]::Floor($i / $c.cols) * $out), $out, $out)
    $sr = New-Object System.Drawing.RectangleF($sx, $sy, $side, $side)
    $g.SetClip($dr)
    $g.DrawImage($src, $dr, $sr, [System.Drawing.GraphicsUnit]::Pixel)
    $g.ResetClip()
  }
  # 濃さを上げる(アルファに gain を掛ける)
  $r2 = New-Object System.Drawing.Rectangle(0, 0, $dst.Width, $dst.Height)
  $d2 = $dst.LockBits($r2, [System.Drawing.Imaging.ImageLockMode]::ReadWrite, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
  $b2 = New-Object byte[] ($d2.Stride * $dst.Height)
  [System.Runtime.InteropServices.Marshal]::Copy($d2.Scan0, $b2, 0, $b2.Length)
  for ($p = 3; $p -lt $b2.Length; $p += 4) { $b2[$p] = [byte][math]::Min(255, [int]($b2[$p] * $c.gain)) }
  [System.Runtime.InteropServices.Marshal]::Copy($b2, 0, $d2.Scan0, $b2.Length)
  $dst.UnlockBits($d2)
  $g.Dispose(); $src.Dispose()
  $path = Join-Path $PSScriptRoot "$($c.name)_128.png"
  $dst.Save($path, [System.Drawing.Imaging.ImageFormat]::Png); $dst.Dispose()
  "{0}: range x {1}-{2} y {3}-{4} side {5:N0} -> {6} ({7} bytes)" -f $c.name, $x0, $x1, $y0, $y1, $side, $path, (Get-Item $path).Length
}
