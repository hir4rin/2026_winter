param([int[]]$Parts)
$S='C:\Users\tsyts\AppData\Local\Temp\claude\s\510950076091\scratchpad'; $G='C:\Users\tsyts\GitHub\2026_winter\2026_winter'
foreach($p in $Parts){ $r="$S\r$p"; if(Test-Path $r){continue}
 New-Item -ItemType Directory "$r\data","$r\Log" -Force|Out-Null
 Get-ChildItem "$G\data" | %{ if($_.PSIsContainer -and $_.Name -notin 'SaveData','Player_CSV'){ New-Item -ItemType Junction -Path "$r\data\$($_.Name)" -Target $_.FullName|Out-Null } else { Copy-Item $_.FullName "$r\data\$($_.Name)" -Recurse } }
 Copy-Item "$G\Render" "$r\Render" -Recurse; Copy-Item "$G\imgui.ini" $r }
