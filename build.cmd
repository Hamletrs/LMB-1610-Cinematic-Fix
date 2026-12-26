@echo off
setlocal
cd /d "%~dp0"
if not exist dist mkdir dist
ml64 /nologo /c /FoRing.obj hud\Ring.asm || exit /b 1
cl /nologo /std:c++17 /W4 /WX /O2 /MT /LD CinematicFix.cpp /Fe:dist\LMB1610CinematicFix.dll /link /DYNAMICBASE /NXCOMPAT || exit /b 1
cl /nologo /std:c++17 /W4 /WX /O2 /MT /LD hud\Hud.cpp Ring.obj /Fe:dist\LMB1610Hud.dll /link /DYNAMICBASE /NXCOMPAT || exit /b 1
cl /nologo /std:c++17 /W4 /WX /O2 /MT Tests.cpp /Fe:dist\CinematicTests.exe || exit /b 1
cl /nologo /std:c++17 /W4 /WX /O2 /MT hud\Tests.cpp Ring.obj /Fo:HudTests.obj /Fe:dist\HudTests.exe || exit /b 1
if "%~2"=="" exit /b 0
dist\CinematicTests.exe .\dist\LMB1610CinematicFix.dll "%~1" "%~2" || exit /b 1
dist\HudTests.exe .\dist\LMB1610Hud.dll "%~2" || exit /b 1
