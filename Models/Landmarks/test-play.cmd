@echo off
setlocal
set "pythonExe=python"
if not "%~1"=="" set "pythonExe=%~f1"
cd /d "%~dp0"
if not exist review mkdir review
set "TMP=%CD%\review"
set "TEMP=%TMP%"
where cl.exe >nul 2>nul
if not errorlevel 1 goto compilerReady
set "vcvars=%NINGLIU_VCVARS%"
set "vswhere=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not defined vcvars if exist "%vswhere%" (
    for /f "usebackq delims=" %%V in (`"%vswhere%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "vcvars=%%V\VC\Auxiliary\Build\vcvars64.bat"
)
if not defined vcvars set "vcvars=%ProgramFiles(x86)%\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if not exist "%vcvars%" (
    echo Set NINGLIU_VCVARS to the full path of vcvars64.bat or use an x64 developer command prompt.
    exit /b 1
)
call "%vcvars%" >nul
if errorlevel 1 exit /b 1
:compilerReady
set "src=..\..\Unreal\Source\Ningliu"
cl /nologo /O2 /EHsc /std:c++20 /utf-8 /W4 /I%src% /Foreview\ /Fereview\site_test.exe site_test.cpp %src%\City.cpp %src%\Movement.cpp
if errorlevel 1 exit /b 1
"%pythonExe%" verify_sites.py --play
exit /b %ERRORLEVEL%
