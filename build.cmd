@echo off
setlocal
cl /nologo /W4 /O2 /MT /LD CinematicFix.cpp /Fe:LMB1610CinematicFix.dll /link /DYNAMICBASE /NXCOMPAT || exit /b 1
cl /nologo /W4 /O2 /MT Tests.cpp /Fe:Tests.exe || exit /b 1
