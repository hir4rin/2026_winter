# hit_mock_src.html に shot\ の画像を埋め込んで hit_mock.html を作る
$dir = Split-Path -Parent $MyInvocation.MyCommand.Path
$src = Get-Content -Raw -Encoding UTF8 (Join-Path $dir "hit_mock_src.html")
function Get-B64($name) { [Convert]::ToBase64String([IO.File]::ReadAllBytes((Join-Path $dir "shot\$name"))) }
$out = $src.Replace("__BG__", "data:image/png;base64,$(Get-B64 'bg.png')").Replace("__ACT__", "data:image/png;base64,$(Get-B64 'actors.png')").Replace("__MASK__", "data:image/png;base64,$(Get-B64 'pmask.png')")
[IO.File]::WriteAllText((Join-Path $dir "hit_mock.html"), $out, (New-Object System.Text.UTF8Encoding $false))
"hit_mock.html を作った"
