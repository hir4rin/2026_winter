# hitshot.exe で被弾モックの素材を shot\ に撮る(ビルドは build.bat)
$dir = Split-Path -Parent $MyInvocation.MyCommand.Path
Push-Location (Join-Path $dir "..\..\2026_winter\data")
Start-Process -Wait -FilePath (Join-Path $dir "hitshot.exe") -ArgumentList (Join-Path $dir "shot"),"Player03.mv1","Player_Weapon\katana_blend.mv1","Stage\TrainingRoom\TrainingRoom.mv1","Enemy\Enemy.mv1","AttackMain","20"
Pop-Location
