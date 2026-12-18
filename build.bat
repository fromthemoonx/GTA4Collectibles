@echo off
rem Builds a ready-to-copy build\plugins folder and the same thing as build\GTA4Collectibles.zip.
rem Needs Visual Studio 2022 or its Build Tools with C++.
setlocal
cd /d "%~dp0"
for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -property installationPath`) do set "VS=%%i"
call "%VS%\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
if not exist build\obj mkdir build\obj
if not exist build\plugins mkdir build\plugins
cl /nologo /std:c++20 /O2 /MT /EHsc /W4 /utf-8 /LD src\main.cpp /Fo:build\obj\ /Fe:build\plugins\GTA4Collectibles.asi /link user32.lib || exit /b 1
copy /y GTA4Collectibles.ini build\plugins\ >nul || exit /b 1
copy /y LICENSE build\plugins\GTA4Collectibles.LICENSE.txt >nul || exit /b 1
"%SystemRoot%\System32\tar.exe" -a -c -f build\GTA4Collectibles.zip -C build plugins || exit /b 1
echo Done: copy build\plugins into the folder that has GTAIV.exe
