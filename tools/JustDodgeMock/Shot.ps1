# dodgeshot.exe でジャスト回避モックの素材を shot\ に撮る(ビルドは build.bat)
# 引数なしで preview(切り抜く範囲を決める用)、-Crop "x,y,w,h" で本番(既定 240,40,560,480)
param([string]$Crop = "")
$dir = Split-Path -Parent $MyInvocation.MyCommand.Path
$args2 = @((Join-Path $dir "shot"),"Player03.mv1","Player_Weapon\katana_blend.mv1","Stage\TrainingRoom\TrainingRoom.mv1","Enemy\Enemy.mv1","Combo_Attack_04_01","7")
if ($Crop -ne "") { $args2 += $Crop.Split(",") } else { $args2 += "preview" }
Push-Location (Join-Path $dir "..\..\2026_winter\data")
Start-Process -Wait -FilePath (Join-Path $dir "dodgeshot.exe") -ArgumentList $args2
Pop-Location

