@echo off
setlocal
cd /d "%~dp0.."
set "vcvars=%ProgramFiles(x86)%\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if defined NINGLIU_VCVARS set "vcvars=%NINGLIU_VCVARS%"
call "%vcvars%" >nul
if errorlevel 1 exit /b 1
set "src=Unreal\Source\Ningliu"
set "obj=.work\posture_input-tests"
if not exist "%obj%" mkdir "%obj%"
cl /nologo /O2 /MT /EHsc /std:c++20 /utf-8 /W4 /WX /I%src% /Fo%obj%\ /Fe%obj%\posture_input.exe tools\test_posture_input.cpp %src%\City.cpp %src%\Movement.cpp %src%\Pathfinder.cpp %src%\BikeFleet.cpp %src%\CourtPlay.cpp %src%\TeachingPlan.cpp
if errorlevel 1 exit /b 1
%obj%\posture_input.exe
exit /b %errorlevel%
