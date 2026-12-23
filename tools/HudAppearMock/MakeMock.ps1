# hud_appear_mock_src.html の @@名前@@ をゲームの画像(base64)に置き換えて hud_appear_mock.html を作る
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$ui = Join-Path $here "..\..\2026_winter\data\UI"
$text = [IO.File]::ReadAllText((Join-Path $here "hud_appear_mock_src.html"))
$text = $text.Replace("@@bg@@", "data:image/jpeg;base64," + [Convert]::ToBase64String([IO.File]::ReadAllBytes((Join-Path $here "bg_train.jpg"))))
foreach ($n in "hud_fill","hud_tassel","hud_markon","UltGaugeBase","UltGauge","UltGaugeColor","UltGauge_circle","hud_ultglow","hud_spark","hud_ultdot","skill_glow","X_hd","Y_hd","A","B","LB","RB") {
    $p = Join-Path $ui "HUD\$n.png"
    if (-not (Test-Path $p)) { $p = Join-Path $ui "button\$n.png" }
    $text = $text.Replace("@@$n@@", "data:image/png;base64," + [Convert]::ToBase64String([IO.File]::ReadAllBytes($p)))
}
[IO.File]::WriteAllText((Join-Path $here "hud_appear_mock.html"), $text, (New-Object Text.UTF8Encoding($false)))
