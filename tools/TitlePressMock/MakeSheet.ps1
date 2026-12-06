# 全部の案を並べた画像を Edge のヘッドレスで撮る(sheet_<フレーム>.png)
param([int[]]$Frames = @(3, 8, 16))
$edge = "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe"
$page = (Resolve-Path "$PSScriptRoot\title_press_mock.html").Path.Replace([char]92, [char]47)
$tmp = Join-Path $env:TEMP "TitlePressMockEdge"
foreach ($f in $Frames) {
  $out = Join-Path $PSScriptRoot "sheet_$f.png"
  & $edge --headless=new --disable-gpu --user-data-dir="$tmp" --hide-scrollbars --window-size=1800,600 --virtual-time-budget=3000 --screenshot="$out" "file:///$page#all,$f" | Out-Null
}
