param($d)
Add-Type -AssemblyName System.Drawing
$w=1076;$h=720; $b=New-Object Drawing.Bitmap $w,$h; $g=[Drawing.Graphics]::FromImage($b); $g.InterpolationMode='HighQualityBicubic'; $g.SmoothingMode='AntiAlias'
$l=[Drawing.Image]::FromFile("$d/stage7.jpg"); $r=[Drawing.Image]::FromFile("$d/stage6.jpg")
$g.DrawImage($l,-250,-100,1280,856)
$top=660;$bot=416
$p=New-Object Drawing.Drawing2D.GraphicsPath; $p.AddPolygon([Drawing.PointF[]]@((New-Object Drawing.PointF $top,0),(New-Object Drawing.PointF $w,0),(New-Object Drawing.PointF $w,$h),(New-Object Drawing.PointF $bot,$h)))
$g.SetClip($p); $g.DrawImage($r,250,0,1076,720); $g.ResetClip()
$dk=New-Object Drawing.Pen ([Drawing.Color]::FromArgb(255,12,6,10)),12; $g.DrawLine($dk,$top,0,$bot,$h)
$rd=New-Object Drawing.Pen ([Drawing.Color]::FromArgb(255,230,45,70)),3; $g.DrawLine($rd,$top,0,$bot,$h)
$enc=[Drawing.Imaging.ImageCodecInfo]::GetImageEncoders()|?{$_.MimeType -eq 'image/jpeg'}; $q=New-Object Drawing.Imaging.EncoderParameters 1; $q.Param[0]=New-Object Drawing.Imaging.EncoderParameter ([Drawing.Imaging.Encoder]::Quality),90L
$b.Save("$d/boss.jpg",$enc,$q)
