# title_press_mock_src.html に背景を埋め込んで title_press_mock.html を作る
$src = Get-Content "$PSScriptRoot\title_press_mock_src.html" -Raw -Encoding UTF8
$b64 = [Convert]::ToBase64String([IO.File]::ReadAllBytes("$PSScriptRoot\bg_title.jpg"))
$out = $src.Replace("__BG__", "data:image/jpeg;base64," + $b64)
[IO.File]::WriteAllText("$PSScriptRoot\title_press_mock.html", $out, (New-Object System.Text.UTF8Encoding $false))
