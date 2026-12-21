# svg/ のカメラの図形を背景が透明な PNG(out/)にする。並べた画像は sheet.png
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$edge = "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe"
if (-not (Test-Path $edge)) { $edge = "$env:ProgramFiles\Microsoft\Edge\Application\msedge.exe" }
$outDir = Join-Path $here "out"
New-Item -ItemType Directory -Force $outDir | Out-Null

function Invoke-Shot($url, $w, $h, $out, $bg) {
    $argList = @("--headless=new", "--disable-gpu", "--hide-scrollbars", "--force-device-scale-factor=1",
        "--default-background-color=$bg", "--user-data-dir=$env:TEMP\camicon_edge", "--window-size=$w,$h",
        "--virtual-time-budget=1000", "--screenshot=$out", $url)
    Start-Process -FilePath $edge -ArgumentList $argList -Wait | Out-Null
    Write-Output ("{0} {1}" -f (Split-Path -Leaf $out), (Test-Path $out))
}

foreach ($f in Get-ChildItem (Join-Path $here "svg") -Filter *.svg) {
    $txt = Get-Content $f.FullName -Raw
    $m = [regex]::Match($txt, 'width="(\d+)" height="(\d+)"')
    $url = "file:///" + ($f.FullName -replace "\\", "/")
    Invoke-Shot $url $m.Groups[1].Value $m.Groups[2].Value (Join-Path $outDir ($f.BaseName + ".png")) "00000000"
}
$sheet = "file:///" + ((Join-Path $here "sheet.html") -replace "\\", "/")
Invoke-Shot $sheet 1600 1700 (Join-Path $here "sheet.png") "F8F3EAFF"
