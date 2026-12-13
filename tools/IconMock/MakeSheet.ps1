# icon_mock.html の 256px の案を並べた画像を Edge のヘッドレスで撮る
# .\MakeSheet.ps1 [向き L/R] [形 sq/rr/ci] [撮り方 headL/headLlo/headR] [出力名]
param([string]$Dir = "L", [string]$Shape = "sq", [string]$Src = "headL", [string]$Out = "sheet_all.png")
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$edge = "C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe"
$url = "file:///" + ($here -replace '\\', '/') + "/icon_mock.html#sheet,$Dir,$Shape,$Src"
$png = Join-Path $here $Out
Start-Process -Wait -FilePath $edge -ArgumentList @("--headless=new", "--disable-gpu", "--hide-scrollbars", "--window-size=1344,1380", "--virtual-time-budget=4000", "--screenshot=$png", $url)
$png
