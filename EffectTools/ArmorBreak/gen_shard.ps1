# アーマーが割れた破片の画像を作る(GB_Shard.png と同じ形で、面は黒・ふちだけ白)
Add-Type -AssemblyName System.Drawing
Add-Type -ReferencedAssemblies System.Drawing @"
using System; using System.Drawing;
public class ArmorShard {
  public static void Make(string src, string dst) {
    using (var a = new Bitmap(src)) using (var b = new Bitmap(a.Width, a.Height, System.Drawing.Imaging.PixelFormat.Format32bppArgb)) {
      int w = a.Width, h = a.Height; const int R = 22;
      for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        var c = a.GetPixel(x, y); if (c.A == 0) { b.SetPixel(x, y, Color.FromArgb(0, 16, 16, 18)); continue; }
        double m = R;
        for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) {
          int p = x + i, q = y + j; bool o = p < 0 || q < 0 || p >= w || q >= h || a.GetPixel(p, q).A < 100;
          if (o) m = Math.Min(m, Math.Sqrt(i * i + j * j)); }
        double e = Math.Max(0, 1 - m / R); e = Math.Min(1, e * 1.8);
        int v = (int)(16 + 239 * e); b.SetPixel(x, y, Color.FromArgb(c.A, v, v, Math.Min(255, v + 2))); }
      b.Save(dst); } } }
"@
$tex = Join-Path $PSScriptRoot '..\..\2026_winter\data\Effect\GuardBreak\Texture'
[ArmorShard]::Make("$tex\GB_Shard.png", "$tex\AB_Shard.png")