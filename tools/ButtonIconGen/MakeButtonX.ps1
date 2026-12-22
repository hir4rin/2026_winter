# A.png(PSD から作った 128px)を時計回りに90度回して(赤い側が左)文字を X に描き替え、高画質の X を作る
#   data/UI/button/X_hd.png : 128px(A・B・Y_hd と同じ大きさ)
Add-Type -AssemblyName System.Drawing
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$btn = Join-Path $here "..\..\2026_winter\data\UI\button"

$src = [Drawing.Bitmap]::FromFile((Join-Path $btn "A.png"))
$bmp = New-Object Drawing.Bitmap 128, 128, ([Drawing.Imaging.PixelFormat]::Format32bppArgb)
$g = [Drawing.Graphics]::FromImage($bmp)
$g.DrawImage($src, 0, 0, 128, 128)
$g.Dispose()
$src.Dispose()
$bmp.RotateFlip([Drawing.RotateFlipType]::Rotate90FlipNone)

$g = [Drawing.Graphics]::FromImage($bmp)
$g.SmoothingMode = 'AntiAlias'
$g.PixelOffsetMode = 'HighQuality'
$red = New-Object Drawing.SolidBrush ([Drawing.Color]::FromArgb(255, 255, 75, 75))
# A の字を消す(内側の細い線は半径約38.5なので、その内側だけ塗る)
$cx = 63.5; $cy = 63.5; $r = 37.0
$g.FillEllipse($red, $cx - $r, $cy - $r, $r * 2, $r * 2)

# X の字(A と同じ高さ約39px、見た目の中心を丸の中心に)
$path = New-Object Drawing.Drawing2D.GraphicsPath
$font = New-Object Drawing.FontFamily "Arial"
$path.AddString("X", $font, [int][Drawing.FontStyle]::Bold, 100, (New-Object Drawing.PointF 0, 0), [Drawing.StringFormat]::GenericTypographic)
$b = $path.GetBounds()
$k = 39.0 / $b.Height
$m = New-Object Drawing.Drawing2D.Matrix
$m.Translate($cx, $cy)
$m.Scale($k, $k)
$m.Translate(-($b.X + $b.Width / 2), -($b.Y + $b.Height / 2))
$path.Transform($m)
$g.FillPath([Drawing.Brushes]::Black, $path)
$g.Dispose()
$bmp.Save((Join-Path $btn "X_hd.png"), [Drawing.Imaging.ImageFormat]::Png)
$bmp.Dispose()
"ok"
