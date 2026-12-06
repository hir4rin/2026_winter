# hit_mock.html の全部の案を同じフレームで並べて撮る(sheet_<フレーム>.png)
param([int[]]$Frames = @(1, 6, 16), [string]$Opt = "", [string]$OutDir = "")
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
if (-not $OutDir) { $OutDir = $here }
$edge = "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe"
if (-not (Test-Path $edge)) { $edge = "$env:ProgramFiles\Microsoft\Edge\Application\msedge.exe" }
$url = "file:///" + ((Join-Path $here "hit_mock.html") -replace "\\", "/")
foreach ($f in $Frames) {
    $out = Join-Path $OutDir "sheet_$f.png"
    $argList = @("--headless=new", "--disable-gpu", "--hide-scrollbars", "--force-device-scale-factor=1",
        "--user-data-dir=$env:TEMP\hitmock_edge", "--window-size=1500,860", "--virtual-time-budget=3000",
        "--screenshot=$out", "$url#all,$f,shot$Opt")
    Start-Process -FilePath $edge -ArgumentList $argList -Wait | Out-Null
    Write-Output ("{0} {1}" -f $f, (Test-Path $out))
}
