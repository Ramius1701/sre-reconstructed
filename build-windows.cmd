@echo off
rem Builds sre.exe on Windows with Microsoft's C++ compiler (Visual Studio or
rem its Build Tools, with "Desktop development with C++").  The C runtime is
rem linked in, so sre.exe runs on its own.
setlocal
cd /d "%~dp0"

where cl >nul 2>nul
if not errorlevel 1 goto build
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto nocompiler
"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath > "%TEMP%\sre-vsdir.txt"
set /p VSDIR=< "%TEMP%\sre-vsdir.txt"
del "%TEMP%\sre-vsdir.txt"
if not defined VSDIR goto nocompiler
call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
where cl >nul 2>nul
if errorlevel 1 goto nocompiler

:build
if not exist build\win mkdir build\win
cl /nologo /std:c++14 /O2 /EHsc /MT /utf-8 /W3 /wd4244 /wd4267 /wd4996 ^
   /D_CRT_SECURE_NO_WARNINGS /D_CRT_NONSTDC_NO_WARNINGS ^
   /Fobuild\win\ /Fdbuild\win\ /Fesre.exe src\*.cpp
exit /b %errorlevel%

:nocompiler
echo Microsoft's C++ compiler wasn't found: install Visual Studio with "Desktop development with C++".
exit /b 1
