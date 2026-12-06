# A.png(PSD から作った 128px)を上下反転して文字を Y に描き替え、高画質の Y を作る
#   data/UI/button/Y_hd.png   : 128px(A・B と同じ大きさ)
#   data/UI/button/Y_skip.png : 列車の終わりの演出のスキップ用。丸が 38px になるようにきれいに縮めたもの(等倍で描く)
Add-Type -AssemblyName System.Drawing
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$btn = Join-Path $here "..\..\2026_winter\data\UI\button"
$skipSize = 50

$src = [Drawing.Bitmap]::FromFile((Join-Path $btn "A.png"))
$bmp = New-Object Drawing.Bitmap 128, 128, ([Drawing.Imaging.PixelFormat]::Format32bppArgb)
$g = [Drawing.Graphics]::FromImage($bmp)
$g.DrawImage($src, 0, 0, 128, 128)
$src.Dispose()
$bmp.RotateFlip([Drawing.RotateFlipType]::RotateNoneFlipY)

$g = [Drawing.Graphics]::FromImage($bmp)
$g.SmoothingMode = 'AntiAlias'
$g.PixelOffsetMode = 'HighQuality'
$red = New-Object Drawing.SolidBrush ([Drawing.Color]::FromArgb(255, 255, 75, 75))
# A の字を消す(内側の細い線は半径約38.5なので、その内側だけ塗る)
$cx = 63.5; $cy = 63.5; $r = 37.0
$g.FillEllipse($red, $cx - $r, $cy - $r, $r * 2, $r * 2)

# Y の字(A と同じ高さ約39px、見た目の中心を丸の中心に)
$path = New-Object Drawing.Drawing2D.GraphicsPath
$font = New-Object Drawing.FontFamily "Arial"
$path.AddString("Y", $font, [int][Drawing.FontStyle]::Bold, 100, (New-Object Drawing.PointF 0, 0), [Drawing.StringFormat]::GenericTypographic)
$b = $path.GetBounds()
$k = 39.0 / $b.Height
$m = New-Object Drawing.Drawing2D.Matrix
$m.Translate($cx, $cy)
$m.Scale($k, $k)
$m.Translate(-($b.X + $b.Width / 2), -($b.Y + $b.Height / 2))
$path.Transform($m)
$g.FillPath([Drawing.Brushes]::Black, $path)
$g.Dispose()
$bmp.Save((Join-Path $btn "Y_hd.png"), [Drawing.Imaging.ImageFormat]::Png)

# 縮めた版
$small = New-Object Drawing.Bitmap $skipSize, $skipSize, ([Drawing.Imaging.PixelFormat]::Format32bppArgb)
$g = [Drawing.Graphics]::FromImage($small)
$g.InterpolationMode = 'HighQualityBicubic'
$g.PixelOffsetMode = 'HighQuality'
$g.CompositingQuality = 'HighQuality'
$attr = New-Object Drawing.Imaging.ImageAttributes
$attr.SetWrapMode([Drawing.Drawing2D.WrapMode]::TileFlipXY)
$g.DrawImage($bmp, (New-Object Drawing.Rectangle 0, 0, $skipSize, $skipSize), 0, 0, 128, 128, [Drawing.GraphicsUnit]::Pixel, $attr)
$g.Dispose()
$small.Save((Join-Path $btn "Y_skip.png"), [Drawing.Imaging.ImageFormat]::Png)
$small.Dispose(); $bmp.Dispose()
"ok"
