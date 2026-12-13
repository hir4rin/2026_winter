# shot\ の撮った画像を絵のある範囲で切り抜いて縮め、icon_mock_src.html に埋め込んで icon_mock.html を作る
# 撮るのは profileshot.exe(ビルドは build.bat、撮り方は README.md)
$dir = Split-Path -Parent $MyInvocation.MyCommand.Path
Add-Type -AssemblyName System.Drawing
Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @"
using System; using System.Drawing; using System.Drawing.Imaging; using System.Runtime.InteropServices;
public static class Crop {
  // 透明度が th を超える所の範囲 [x,y,w,h]
  public static int[] Bounds(Bitmap b, int th) {
    var d = b.LockBits(new Rectangle(0,0,b.Width,b.Height), ImageLockMode.ReadOnly, PixelFormat.Format32bppArgb);
    byte[] p = new byte[d.Stride*b.Height]; Marshal.Copy(d.Scan0, p, 0, p.Length); b.UnlockBits(d);
    int x0=b.Width,y0=b.Height,x1=-1,y1=-1;
    for (int y=0;y<b.Height;y++) for (int x=0;x<b.Width;x++) if (p[y*d.Stride+x*4+3]>th) { if(x<x0)x0=x; if(x>x1)x1=x; if(y<y0)y0=y; if(y>y1)y1=y; }
    return new int[]{x0,y0,x1-x0+1,y1-y0+1};
  }
}
"@

# 名前, 撮った画像, 下を切る(胸から上の画像の高さの割合。0 で切らない)
$list = @(
  @("headL", "u2", 0.57),
  @("headLlo", "u7", 0.57),
  @("bodyIdle", "body_0", 0),
  @("bodyThrust", "body_4", 0),
  @("bodyExec", "body_6", 0),
  @("bodyLeap", "body_7", 0),
  @("bodyRise", "body_8", 0),
  @("bodyDash", "body_11", 0)
)
$max = 400
$js = "const IMG = {`n"
foreach ($e in $list) {
  $src = [System.Drawing.Bitmap]::FromFile("$dir\shot\$($e[1]).png")
  $bb = [Crop]::Bounds($src, 40)
  if ($e[2] -gt 0) { $bb[3] = [int]($src.Height * $e[2]) - $bb[1] }
  $s = [math]::Min(1.0, $max / [math]::Max($bb[2], $bb[3]))
  $w = [int]($bb[2] * $s); $h = [int]($bb[3] * $s)
  $dst = New-Object System.Drawing.Bitmap $w, $h
  $g = [System.Drawing.Graphics]::FromImage($dst)
  $g.InterpolationMode = "HighQualityBicubic"
  $g.DrawImage($src, (New-Object System.Drawing.Rectangle 0, 0, $w, $h), $bb[0], $bb[1], $bb[2], $bb[3], "Pixel")
  $g.Dispose()
  $ms = New-Object System.IO.MemoryStream
  $dst.Save($ms, [System.Drawing.Imaging.ImageFormat]::Png)
  $b64 = [Convert]::ToBase64String($ms.ToArray())
  # 目の位置を切り抜いた画像の座標に直す
  $eye = "null"
  $txt = "$dir\shot\$($e[1]).txt"
  if (Test-Path $txt) {
    $l = (Get-Content $txt | Where-Object { $_ -match '^cng_eye_l' }) -split ' '
    $eye = "[{0:F1},{1:F1}]" -f (([double]$l[1] - $bb[0]) * $s), (([double]$l[2] - $bb[1]) * $s)
  }
  $js += "  $($e[0]): {w:$w, h:$h, eye:$eye, src:'data:image/png;base64,$b64'},`n"
  $src.Dispose(); $dst.Dispose()
}
$js += "};`n"

# タイトルロゴ(data/UI/Title)。5枚とも logo.png の絵の範囲で同じく切り抜く
$tdir = "$dir\..\..\2026_winter\data\UI\Title"
$full = [System.Drawing.Bitmap]::FromFile("$tdir\logo.png")
$bb = [Crop]::Bounds($full, 8)
$full.Dispose()
$s = [math]::Min(1.0, 520 / [math]::Max($bb[2], $bb[3]))
$w = [int]($bb[2] * $s); $h = [int]($bb[3] * $s)
$js += "const LOGO = {w:$w, h:$h,`n"
foreach ($n in "logo", "logo_back", "logo_cut", "logo_red", "logo_steel") {
  $src = [System.Drawing.Bitmap]::FromFile("$tdir\$n.png")
  $dst = New-Object System.Drawing.Bitmap $w, $h
  $g = [System.Drawing.Graphics]::FromImage($dst)
  $g.InterpolationMode = "HighQualityBicubic"
  $g.DrawImage($src, (New-Object System.Drawing.Rectangle 0, 0, $w, $h), $bb[0], $bb[1], $bb[2], $bb[3], "Pixel")
  $g.Dispose()
  $ms = New-Object System.IO.MemoryStream
  $dst.Save($ms, [System.Drawing.Imaging.ImageFormat]::Png)
  $js += "  $n`: 'data:image/png;base64,$([Convert]::ToBase64String($ms.ToArray()))',`n"
  # 字だけの範囲
  if ($n -eq "logo_steel") {
    $cb = [Crop]::Bounds($dst, 20)
    $js += "  charBox: [$($cb -join ',')],`n"
  }
  $src.Dispose(); $dst.Dispose()
}
# 斬った線(logo_cut.csv の点と向き)
$c = (Get-Content "$tdir\logo_cut.csv")[1] -split ','
$js += ("  cut: [{0:F1},{1:F1},{2},{3}]," -f (([double]$c[0] - $bb[0]) * $s), (([double]$c[1] - $bb[1]) * $s), $c[2], $c[3]) + "`n};"
$html = [System.IO.File]::ReadAllText("$dir\icon_mock_src.html", [System.Text.Encoding]::UTF8)
$html = $html.Replace("/*IMG*/", $js)
[System.IO.File]::WriteAllText("$dir\icon_mock.html", $html, (New-Object System.Text.UTF8Encoding $false))
"icon_mock.html {0:N0} KB" -f ((Get-Item "$dir\icon_mock.html").Length / 1KB)

