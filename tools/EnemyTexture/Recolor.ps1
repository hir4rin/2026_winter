# テクスチャの青い所(色相 170〜250°)の色相を変える
# Recolor.ps1 -Src 元.png -Dst 出力.png -Hue 目標の色相(度) [-SatRate 彩度の倍率] [-ValRate 明るさの倍率] [-ArmorRate 白い鎧の明るさ]
param([string]$Src, [string]$Dst, [double]$Hue, [double]$SatRate = 1.0, [double]$ValRate = 1.0, [double]$ArmorRate = 1.0)
Add-Type -AssemblyName System.Drawing
$bmp = New-Object System.Drawing.Bitmap $Src
$w = $bmp.Width; $h = $bmp.Height
$rect = New-Object System.Drawing.Rectangle 0, 0, $w, $h
$data = $bmp.LockBits($rect, 'ReadWrite', [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
$n = $w * $h * 4
$buf = New-Object byte[] $n
[System.Runtime.InteropServices.Marshal]::Copy($data.Scan0, $buf, 0, $n)
$code = @"
public static class Rc {
  public static void Run(byte[] p, double hue, double satRate, double valRate, double armorRate) {
    for (int i = 0; i < p.Length; i += 4) {
      double b = p[i] / 255.0, g = p[i+1] / 255.0, r = p[i+2] / 255.0;
      double mx = System.Math.Max(r, System.Math.Max(g, b)), mn = System.Math.Min(r, System.Math.Min(g, b));
      double d = mx - mn, s = mx > 0 ? d / mx : 0, v = mx, hh = 0;
      if (d > 0) {
        if (mx == r) hh = 60 * (((g - b) / d) % 6);
        else if (mx == g) hh = 60 * ((b - r) / d + 2);
        else hh = 60 * ((r - g) / d + 4);
        if (hh < 0) hh += 360;
      }
      // 青の度合い(色相が近く彩度がある所)
      double dist = System.Math.Abs(hh - 210);
      double wHue = dist < 40 ? 1.0 : (dist < 60 ? (60 - dist) / 20.0 : 0.0);
      double wSat = System.Math.Min(1.0, System.Math.Max(0.0, (s - 0.12) / 0.15));
      double k = wHue * wSat;
      double nh = hh, ns = s, nv = v;
      if (k > 0) {
        nh = hh + (hue - 210 + (hh - 210) * -0.3) * k; // 青の幅を少し寄せる
        ns = s * (1 + (satRate - 1) * k);
        nv = v * (1 + (valRate - 1) * k);
      }
      // 白い鎧(彩度が低い明るい所)
      double wArmor = (1 - k) * System.Math.Min(1.0, System.Math.Max(0.0, (v - 0.55) / 0.2));
      nv = nv * (1 + (armorRate - 1) * wArmor);
      nh = ((nh % 360) + 360) % 360; ns = System.Math.Min(1, System.Math.Max(0, ns)); nv = System.Math.Min(1, System.Math.Max(0, nv));
      double c = nv * ns, x = c * (1 - System.Math.Abs((nh / 60) % 2 - 1)), m = nv - c, rr = 0, gg = 0, bb = 0;
      int sec = (int)(nh / 60) % 6;
      if (sec == 0) { rr = c; gg = x; } else if (sec == 1) { rr = x; gg = c; } else if (sec == 2) { gg = c; bb = x; }
      else if (sec == 3) { gg = x; bb = c; } else if (sec == 4) { rr = x; bb = c; } else { rr = c; bb = x; }
      p[i] = (byte)System.Math.Round((bb + m) * 255); p[i+1] = (byte)System.Math.Round((gg + m) * 255); p[i+2] = (byte)System.Math.Round((rr + m) * 255);
    }
  }
}
"@
if (-not ("Rc" -as [type])) { Add-Type -TypeDefinition $code }
[Rc]::Run($buf, $Hue, $SatRate, $ValRate, $ArmorRate)
[System.Runtime.InteropServices.Marshal]::Copy($buf, 0, $data.Scan0, $n)
$bmp.UnlockBits($data)
$bmp.Save($Dst, [System.Drawing.Imaging.ImageFormat]::Png)
$bmp.Dispose()
