# スキルのボタンUIの画像を skill_icon_parts.html から作る(Edge のヘッドレスで撮る)
# 出力: 2026_winter/data/UI/HUD/skill_weak.png / skill_heavy.png / skill_ring.png / skill_glow.png / skill_disc.png
# 大きさはゲームで一番大きく描くときの大きさ(縮めると荒くなるので、前もって縮めておく)
param([string]$OutDir = "", [string[]]$Parts = @("weak", "heavy", "ring", "glow", "disc"))
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
if ($OutDir -eq "") { $OutDir = Join-Path $here "..\..\2026_winter\data\UI\HUD" }
$OutDir = (Resolve-Path $OutDir).Path
$edge = "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe"
if (-not (Test-Path $edge)) { $edge = "$env:ProgramFiles\Microsoft\Edge\Application\msedge.exe" }
$html = (Resolve-Path (Join-Path $here "skill_icon_parts.html")).Path
$url = "file:///" + ($html -replace "\\", "/")
$partDefs = @(
    @{ Name = "weak";  S = 72 },   # アイコン(64 を LB で 1.12 倍)
    @{ Name = "heavy"; S = 72 },
    @{ Name = "ring";  S = 90 },   # ゲージの菱形の輪(アイコンの外にぴったり付く)
    @{ Name = "glow";  S = 128 },  # 光(加算)
    @{ Name = "disc";  S = 72 }    # 菱形(暗い幕)
)
foreach ($p in ($partDefs | Where-Object { $Parts -contains $_.Name })) {
    $out = Join-Path $OutDir ("skill_" + $p.Name + ".png")
    $argList = @("--headless=new", "--disable-gpu", "--hide-scrollbars", "--force-device-scale-factor=1",
        "--default-background-color=00000000", "--user-data-dir=$env:TEMP\skillicon_edge", "--window-size=$($p.S),$($p.S)", "--virtual-time-budget=1000",
        "--screenshot=$out", "$url`?part=$($p.Name)&size=$($p.S)")
    Start-Process -FilePath $edge -ArgumentList $argList -Wait | Out-Null
    Write-Output ("{0} {1}" -f $p.Name, (Test-Path $out))
}
