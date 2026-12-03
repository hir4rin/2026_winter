# tutorial_mock_src.html に data/UI の画像と背景(ポーズのモックのゲーム画面)を埋め込んで tutorial_mock.html を作る
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$data = Join-Path $here "..\..\2026_winter\data\UI"
$files = [ordered]@{
  frame = "Menu\frame9.png"; selectBase = "Menu\select_base.png"; halftone = "Menu\halftone.png"
  glow = "Menu\glow.png"; bracket = "Menu\bracket.png"; lineFade = "Menu\line_fade.png"
  grid = "Menu\grid.png"; rain = "Menu\rain.png"; vignette = "Menu\vignette.png"
  btnA = "button\A.png"; btnB = "button\B.png"; btnX = "button\X.png"; btnY = "button\Y.png"
  btnRB = "button\RB.png"; btnLB = "button\LB.png"; btnRT = "button\RT.png"; btnLT = "button\LT.png"
}
$parts = foreach ($k in $files.Keys) {
  $b64 = [Convert]::ToBase64String([IO.File]::ReadAllBytes((Join-Path $data $files[$k])))
  "  ${k}: 'data:image/png;base64,$b64'"
}
$pause = [IO.File]::ReadAllText((Join-Path $here "..\PauseMock\pause_mock.html"), [Text.Encoding]::UTF8)
$m = [Regex]::Match($pause, "game: '(data:image/[a-z]+;base64,[A-Za-z0-9+/=]+)'")
$parts += "  game: '$($m.Groups[1].Value)'"
$obj = "{`n" + ($parts -join ",`n") + "`n}"
$src = [IO.File]::ReadAllText((Join-Path $here "tutorial_mock_src.html"), [Text.Encoding]::UTF8)
$out = $src.Replace("/*SRC*/{}/*SRC*/", $obj)
[IO.File]::WriteAllText((Join-Path $here "tutorial_mock.html"), $out, (New-Object Text.UTF8Encoding $false))
"done"
