# justdodge_mock_src.html に shot\ の画像と位置を埋め込んで justdodge_mock.html を作る
$dir = Split-Path -Parent $MyInvocation.MyCommand.Path
$src = Get-Content -Raw -Encoding UTF8 (Join-Path $dir "justdodge_mock_src.html")
function Get-Uri($path) { "data:image/png;base64," + [Convert]::ToBase64String([IO.File]::ReadAllBytes((Join-Path $dir $path))) }
$pos = Get-Content -Raw -Encoding UTF8 (Join-Path $dir "shot\pos.js")
$out = $src.Replace('<script src="shot/pos.js"></script>', "<script>`n$pos</script>")
$out = $out.Replace('"shot/bg.png"', '"' + (Get-Uri 'shot\bg.png') + '"')
$out = $out.Replace('"shot/enemy.png"', '"' + (Get-Uri 'shot\enemy.png') + '"')
$out = $out.Replace('"shot/player.png"', '"' + (Get-Uri 'shot\player.png') + '"')
$out = $out.Replace('"../../2026_winter/data/UI/button/Y.png"', '"' + (Get-Uri '..\..\2026_winter\data\UI\button\Y.png') + '"')
[IO.File]::WriteAllText((Join-Path $dir "justdodge_mock.html"), $out, (New-Object System.Text.UTF8Encoding $false))
"justdodge_mock.html を作った"
