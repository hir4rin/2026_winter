# 全部の案を並べた画像を Edge のヘッドレスで撮る(sheet_<フレーム>.png)
param([int[]]$Frames = @(70, 150, 206), [int]$Stage = 1, [string[]]$Groups = @("all", "allM"))
$edge = "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe"
$page = (Resolve-Path "$PSScriptRoot\loading_mock.html").Path.Replace([char]92, [char]47)
$tmp = Join-Path $env:TEMP "LoadingMockEdge"
foreach ($grp in $Groups) { foreach ($f in $Frames) {
  $name = @{ all = "sheet_$f.png"; allM = "sheetM_$f.png"; allP = "sheetP_$f.png" }[$grp]
  $out = Join-Path $PSScriptRoot $name
  & $edge --headless=new --disable-gpu --user-data-dir="$tmp" --hide-scrollbars --window-size=1920,1440 --virtual-time-budget=4000 --screenshot="$out" "file:///$page#$grp,$f,$Stage" | Out-Null
}
}
