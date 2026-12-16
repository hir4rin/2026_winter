# 攻撃の息のボイスを breath_voice_tool.html のプリセットから WAV に書き出す(Edge のヘッドレスで合成する)
$ErrorActionPreference = 'Stop'
$here = $PSScriptRoot
$out = Join-Path $here 'out'
New-Item -ItemType Directory -Force $out | Out-Null
$edge = "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe"
if (-not (Test-Path $edge)) { $edge = "$env:ProgramFiles\Microsoft\Edge\Application\msedge.exe" }
$url = ([Uri](Join-Path $here 'breath_voice_tool.html')).AbsoluteUri + '#export'
$dom = & $edge --headless=new --disable-gpu "--user-data-dir=$env:TEMP\voicegen_edge" --virtual-time-budget=5000 --dump-dom $url | Out-String
$m = [regex]::Match($dom, '(?ms)BEGIN\r?\n(.*?)\r?\nEND')
if (-not $m.Success) { throw '書き出しの結果が見つからない' }
foreach ($line in $m.Groups[1].Value -split "`n") {
    $i = $line.IndexOf(':'); if ($i -lt 0) { continue }
    $name = $line.Substring(0, $i).Trim()
    $file = $name
    $path = Join-Path $out "voice_$file.wav"
    [IO.File]::WriteAllBytes($path, [Convert]::FromBase64String($line.Substring($i + 1).Trim()))
    Write-Output $path
}
