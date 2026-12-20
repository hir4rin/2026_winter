@echo off
cd /d %~dp0
if exist modelshot_new.exe move /y modelshot_new.exe modelshot.exe >nul 2>&1
if not exist modelshot.exe call ".\build.bat"
start "" ".\modelshot.exe"
