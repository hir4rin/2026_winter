# portfolio_color_mock_src.html に template_data.js を埋め込む。-Shot で並べた画像も撮る
param([switch]$Shot)
$d=$PSScriptRoot
$u=New-Object Text.UTF8Encoding $false
$h=[IO.File]::ReadAllText("$d\portfolio_color_mock_src.html",$u).Replace('/*DATA*/',[IO.File]::ReadAllText("$d\template_data.js",$u))
[IO.File]::WriteAllText("$d\portfolio_color_mock.html",$h,$u)
if($Shot){
 $e='C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe'
 $url='file:///'+($d -replace '\\','/')+'/portfolio_color_mock.html'
 foreach($n in 1,3,4,11){
  Start-Process $e -ArgumentList '--headless=new','--disable-gpu','--hide-scrollbars',"--user-data-dir=$env:TEMP\pf_edge",'--virtual-time-budget=4000','--window-size=1920,1520',"--screenshot=$d\sheet_color_p$n.png","$url#all,$n,shot" -Wait
 }
}