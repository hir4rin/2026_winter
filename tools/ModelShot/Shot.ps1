# shots.csv の分を out/ に撮る。.\Shot.ps1 で全部、.\Shot.ps1 player_slash で1枚
# .\Shot.ps1 -Strip player Combo_Attack_01_01 で、アニメを10コマ並べた画像 out/strip.png(時間を選ぶ用)
param([string]$Name = "", [string]$Anim = "", [switch]$Strip, [string]$Yaw = "25")
$dir = Split-Path -Parent $MyInvocation.MyCommand.Path
$out = Join-Path $dir "out"
New-Item -ItemType Directory -Force $out | Out-Null
if ($Strip) { $a = @("strip", $Name, "`"$Anim`"", "`"$out\strip.png`"", $Yaw) }
else { $a = @("shots", "`"$dir\shots.csv`"", "`"$out`""); if ($Name -ne "") { $a += $Name } }
$p = Start-Process -Wait -PassThru -WorkingDirectory (Join-Path $dir "..\..\2026_winter") -FilePath (Join-Path $dir "modelshot.exe") -ArgumentList $a
if ($Strip) { if ($p.ExitCode -eq 0) { Write-Host "out\strip.png" } else { Write-Host "失敗(キャラかアニメの名前を確認)" } }
else { Get-Content (Join-Path $out "log.txt") }
