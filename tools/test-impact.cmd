@echo off
setlocal
cd /d "%~dp0.."
set "vcvars=%NINGLIU_VCVARS%"
set "vswhere=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not defined vcvars if exist "%vswhere%" (
    for /f "usebackq delims=" %%V in (`"%vswhere%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "vcvars=%%V\VC\Auxiliary\Build\vcvars64.bat"
)
if not exist "%vcvars%" (
    echo Set NINGLIU_VCVARS to the full path of vcvars64.bat.
    exit /b 1
)
call "%vcvars%" >nul
if errorlevel 1 exit /b 1
set "src=Unreal\Source\Ningliu"
set "obj=.work\impact-tests"
if not exist "%obj%" mkdir "%obj%"
cl /nologo /O2 /MT /EHsc /std:c++20 /utf-8 /W4 /WX /I%src% /Fo%obj%\ /Fe%obj%\impact.exe tools\test_impact.cpp %src%\City.cpp %src%\Movement.cpp
if errorlevel 1 exit /b 1
%obj%\impact.exe
exit /b %errorlevel%
