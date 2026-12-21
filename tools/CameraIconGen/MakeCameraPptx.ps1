# カメラの図形を SVG の画像のまま並べて camera_shapes.pptx を作る(コピペ用)
# 画像なので拡大・縮小しても線の太さ・点線の間隔が一緒に変わって形が崩れない。縦横比は固定
# (前は PowerPoint の図形で描いたが、拡大・縮小で線の太さが変わらず崩れた)
# -Test を付けると、縮めた・広げたコピーを並べた確認の画像 camera_shapes_png/test.png も作る
param([switch]$Test)
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$out = Join-Path $here "camera_shapes2.pptx"
function ConvertTo-Bgr([string]$hex) {
    $r = [Convert]::ToInt32($hex.Substring(1, 2), 16); $g = [Convert]::ToInt32($hex.Substring(3, 2), 16); $b = [Convert]::ToInt32($hex.Substring(5, 2), 16)
    return $r + 256 * $g + 65536 * $b
}
$items = @(
    @{ File = "camera_line";                 Label = "③ 線だけ";           X = 40;  Y = 50;  W = 200 },
    @{ File = "camera_line_dash";            Label = "③ 点線";             X = 280; Y = 50;  W = 200 },
    @{ File = "camera_view_side";            Label = "④ 視野＋注視点";     X = 40;  Y = 250; W = 290 },
    @{ File = "camera_view_side_dash";       Label = "④ 視野のふちを点線"; X = 340; Y = 250; W = 290 },
    @{ File = "camera_view_side_dash_ghost"; Label = "④ 全部点線";         X = 640; Y = 250; W = 290 }
)
$app = New-Object -ComObject PowerPoint.Application
$pres = $app.Presentations.Add(0)
$pres.PageSetup.SlideWidth = 960
$pres.PageSetup.SlideHeight = 540
$slide = $pres.Slides.Add(1, 12)
$slide.FollowMasterBackground = 0
$slide.Background.Fill.ForeColor.RGB = (ConvertTo-Bgr "#F8F3EA")
function Add-Label($sl, $x, $y, $text) {
    $lb = $sl.Shapes.AddTextbox(1, $x, $y, 600, 22)
    $lb.TextFrame.TextRange.Text = $text
    $lb.TextFrame.TextRange.Font.Size = 12
    $lb.TextFrame.TextRange.Font.Color.RGB = (ConvertTo-Bgr "#33291F")
}
Add-Label $slide 40 14 "カメラの図形(コピーして貼る。角をドラッグして拡大・縮小しても崩れない)"
$pics = @{}
foreach ($it in $items) {
    Add-Label $slide $it.X $it.Y $it.Label
    $pic = $slide.Shapes.AddPicture((Join-Path $here ("svg\" + $it.File + ".svg")), 0, -1, $it.X, $it.Y + 26)
    $pic.LockAspectRatio = -1
    $pic.Width = [single]$it.W
    $pic.Name = $it.File
    $pics[$it.File] = $pic
}
$pres.SaveAs($out)
$pres.Export((Join-Path $here "camera_shapes_png"), "PNG", 1920, 1080)

if ($Test) {
    # 縮めた(0.3倍)・広げた(2倍)コピーを2枚目に置いて撮る。保存はしない
    $s2 = $pres.Slides.Add(2, 12)
    $s2.FollowMasterBackground = 0
    $s2.Background.Fill.ForeColor.RGB = (ConvertTo-Bgr "#F8F3EA")
    $x = 20
    foreach ($n in @("camera_line", "camera_line_dash", "camera_view_side_dash_ghost")) {
        $pics[$n].Copy(); $small = $s2.Shapes.Paste().Item(1)
        $small.Width = [single]($pics[$n].Width * 0.3); $small.Left = [single]$x; $small.Top = [single]20; $x += $small.Width + 20
    }
    $pics["camera_line_dash"].Copy(); $big = $s2.Shapes.Paste().Item(1)
    $big.Width = [single]400; $big.Left = [single]20; $big.Top = [single]120
    $pics["camera_view_side_dash"].Copy(); $big2 = $s2.Shapes.Paste().Item(1)
    $big2.Width = [single]500; $big2.Left = [single]440; $big2.Top = [single]120
    $s2.Export((Join-Path $here "camera_shapes_png\test.png"), "PNG", 1920, 1080)
}
$pres.Close()
Write-Output $out
