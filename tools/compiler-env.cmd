@echo off
rem Called under each test's setlocal so cl, include and lib survive this script.
set "vcvars=%NINGLIU_VCVARS%"
set "vswhere=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not defined vcvars if exist "%vswhere%" (
    for /f "usebackq delims=" %%V in (`"%vswhere%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "vcvars=%%V\VC\Auxiliary\Build\vcvars64.bat"
)
if not defined vcvars set "vcvars=%ProgramFiles(x86)%\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if not exist "%vcvars%" (
    echo Set NINGLIU_VCVARS to the full path of vcvars64.bat. 1>&2
    exit /b 1
)
call "%vcvars%" >nul
if errorlevel 1 exit /b 1
set "ningliu_cxx=/nologo /O2 /EHsc /std:c++20 /utf-8 /W4"
exit /b 0
