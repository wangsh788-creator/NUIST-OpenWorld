@echo off
setlocal
cd /d "%~dp0.."
set "vcvars=%ProgramFiles(x86)%\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if defined NINGLIU_VCVARS set "vcvars=%NINGLIU_VCVARS%"
call "%vcvars%" >nul
if errorlevel 1 exit /b 1
set "src=Unreal\Source\Ningliu"
set "obj=.work\mingde-tests"
if not exist "%obj%" mkdir "%obj%"
set "TEMP=%CD%\%obj%"
set "TMP=%TEMP%"
cl /nologo /O2 /MT /EHsc /std:c++20 /utf-8 /W4 /I%src% /Fo%obj%\ /Fe%obj%\mingde.exe tools\test_mingde.cpp %src%\City.cpp %src%\Movement.cpp %src%\BikeFleet.cpp %src%\Pathfinder.cpp %src%\TeachingPlan.cpp
if errorlevel 1 exit /b 1
%obj%\mingde.exe
exit /b %errorlevel%
