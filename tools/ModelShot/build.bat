@echo off
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
cd /d %~dp0
set INC=%~dp0..\..\EffekseerForDXLib
set GAME=%~dp0..\..\2026_winter
set IG=%GAME%\imgui
if not exist obj mkdir obj
cl /nologo /utf-8 /std:c++20 /wd4828 /wd4010 /EHsc /MT /O2 /DNDEBUG /D_CRT_SECURE_NO_WARNINGS /I "%INC%" /I "%GAME%" /I "%IG%" /I "%IG%\backends" modelshot.cpp "%GAME%\Render\ModelShaderManager.cpp" "%GAME%\Render\CharacterLook.cpp" "%GAME%\Render\SwordLook.cpp" "%IG%\imgui.cpp" "%IG%\imgui_draw.cpp" "%IG%\imgui_tables.cpp" "%IG%\imgui_widgets.cpp" "%IG%\backends\imgui_impl_win32.cpp" "%IG%\backends\imgui_impl_dx11.cpp" /Foobj\ /Fe:modelshot.exe /link /LIBPATH:"%INC%" /SUBSYSTEM:WINDOWS
