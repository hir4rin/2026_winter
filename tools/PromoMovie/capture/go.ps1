param([int[]]$Parts,[int]$Every=1,[int]$Sec=100)
$S='C:\Users\tsyts\AppData\Local\Temp\claude\s\510950076091\scratchpad'
& "$S\mkrun.ps1" -Parts $Parts
$ps=@{}
foreach($p in $Parts){ $l="$S\r$p\Log"; Get-ChildItem $l -Directory|Remove-Item -Recurse -Force; Remove-Item "$l\*.csv" -ErrorAction SilentlyContinue
 $x=Start-Process "$S\test\2026_winter\x64\Release\2026_winter.exe" -ArgumentList "-part=$p","-every=$Every" -WorkingDirectory "$S\r$p" -PassThru; $null=$x.Handle; $ps[$p]=$x }
$end=(Get-Date).AddSeconds($Sec)
foreach($p in $Parts){ $left=[int]([Math]::Max(1,($end-(Get-Date)).TotalMilliseconds)); if(-not $ps[$p].WaitForExit($left)){$ps[$p].Kill();"$p timeout"}else{"$p exit $('{0:X}' -f $ps[$p].ExitCode)"}; Get-ChildItem "$S\r$p\Log" -Directory|%{"  $($_.Name) $((Get-ChildItem $_.FullName).Count)"} }
