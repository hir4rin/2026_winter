# justdodge_mock.html の組み合わせを同じフレームで並べて撮る(sheet_<フレーム>.png)
param([int[]]$Frames = @(2, 20, 43), [string]$OutDir = "")
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
if (-not $OutDir) { $OutDir = $here }
$edge = "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe"
if (-not (Test-Path $edge)) { $edge = "$env:ProgramFiles\Microsoft\Edge\Application\msedge.exe" }
$url = "file:///" + ((Join-Path $here "justdodge_mock.html") -replace "\\", "/")
foreach ($f in $Frames) {
    $out = Join-Path $OutDir "sheet_$f.png"
    $argList = @("--headless=new", "--disable-gpu", "--hide-scrollbars", "--force-device-scale-factor=1",
        "--user-data-dir=$env:TEMP\justdodge_edge", "--window-size=1500,580", "--virtual-time-budget=4000",
        "--screenshot=$out", "$url#all,$f,shot")
    Start-Process -FilePath $edge -ArgumentList $argList -Wait | Out-Null
    Write-Output ("{0} {1}" -f $f, (Test-Path $out))
}
