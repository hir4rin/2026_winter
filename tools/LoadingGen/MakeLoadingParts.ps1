# ローディング画面の画像を loading_parts.html から作る(Edge のヘッドレスで撮る)
# 出力: 2026_winter/data/UI/Loading/tone0〜5.png(赤黒の墨絵) / reveal0〜5.png(墨がにじむ順番、白い所ほど先) / enso.png / seal.png / band.png
# 番号は StageType(0 テスト〜5 トレーニング)。-Parts enso のように一部だけ作れる
param([string[]]$Parts = @("enso", "seal", "band"))#tone・reveal は墨の版(今は使っていない)
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$outDir = Join-Path $here "..\..\2026_winter\data\UI\Loading"
New-Item -ItemType Directory -Force $outDir | Out-Null
$outDir = (Resolve-Path $outDir).Path
$edge = "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe"
if (-not (Test-Path $edge)) { $edge = "$env:ProgramFiles\Microsoft\Edge\Application\msedge.exe" }
$html = (Resolve-Path (Join-Path $here "loading_parts.html")).Path
$url = "file:///" + ($html -replace "\\", "/")

function Shot([string]$query, [int]$w, [int]$h, [string]$name, [int]$budget) {
    $out = Join-Path $outDir $name
    $argList = @("--headless=new", "--disable-gpu", "--hide-scrollbars", "--force-device-scale-factor=1", "--allow-file-access-from-files",
        "--default-background-color=00000000", "--user-data-dir=$env:TEMP\loadinggen_edge", "--window-size=$w,$h", "--virtual-time-budget=$budget",
        "--screenshot=$out", "$url`?$query")
    Start-Process -FilePath $edge -ArgumentList $argList -Wait | Out-Null
    Write-Output ("{0} {1}" -f $name, (Test-Path $out))
}

for ($i = 0; $i -lt 6; $i++) {
    if ($Parts -contains "tone") { Shot "part=tone&img=stage$i" 1280 720 "tone$i.png" 3000 }
    if ($Parts -contains "reveal") { Shot "part=reveal&seed=$($i + 1)" 1280 720 "reveal$i.png" 60000 }
}
if ($Parts -contains "enso") { Shot "part=enso" 256 256 "enso.png" 1000 }
if ($Parts -contains "seal") { Shot "part=seal" 128 128 "seal.png" 1000 }
if ($Parts -contains "band") { Shot "part=band" 980 74 "band.png" 1000 }
