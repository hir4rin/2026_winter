# 敵のHP UI(K07)の画像を enemyhp_parts.html から作る(Edge のヘッドレスで撮る)
# 出力: 2026_winter/data/UI/EnemyHp/enemyhp_frame.png / enemyhp_fill.png / enemyhp_gem.png
param([string]$OutDir = "")
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
if ($OutDir -eq "") { $OutDir = Join-Path $here "..\..\2026_winter\data\UI\EnemyHp" }
New-Item -ItemType Directory -Force $OutDir | Out-Null
$OutDir = (Resolve-Path $OutDir).Path
$edge = "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe"
if (-not (Test-Path $edge)) { $edge = "$env:ProgramFiles\Microsoft\Edge\Application\msedge.exe" }
$html = (Resolve-Path (Join-Path $here "enemyhp_parts.html")).Path
$url = "file:///" + ($html -replace "\\", "/")
$partDefs = @(
    @{ Name = "frame"; W = 456; H = 104 },
    @{ Name = "fill";  W = 64;  H = 24 },
    @{ Name = "gem";   W = 32;  H = 32 }
)
foreach ($p in $partDefs) {
    $out = Join-Path $OutDir ("enemyhp_" + $p.Name + ".png")
    $argList = @("--headless=new", "--disable-gpu", "--hide-scrollbars", "--force-device-scale-factor=1",
        "--default-background-color=00000000", "--user-data-dir=$env:TEMP\enemyhpgen_edge", "--window-size=$($p.W),$($p.H)", "--virtual-time-budget=1000",
        "--screenshot=$out", "$url`?part=$($p.Name)")
    Start-Process -FilePath $edge -ArgumentList $argList -Wait | Out-Null
    Write-Output ("{0} {1}" -f $p.Name, (Test-Path $out))
}
