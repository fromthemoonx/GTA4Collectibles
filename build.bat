@echo off
rem Builds build\GTA4Collectibles.asi. Needs Visual Studio 2022 or its Build Tools with C++.
setlocal
cd /d "%~dp0"
for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -property installationPath`) do set "VS=%%i"
call "%VS%\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
if not exist build mkdir build
cl /nologo /std:c++20 /O2 /MT /EHsc /W4 /utf-8 /LD src\main.cpp /Fo:build\ /Fe:build\GTA4Collectibles.asi /link user32.lib || exit /b 1
copy /y GTA4Collectibles.ini build\ >nul
