@echo off
setlocal
cd /d "%~dp0.."
call "%~dp0compiler-env.cmd"
if errorlevel 1 exit /b 1
set "src=Unreal\Source\Ningliu"
set "obj=.work\posture_input-tests"
if not exist "%obj%" mkdir "%obj%"
cl %ningliu_cxx% /MT /WX /I%src% /Fo%obj%\ /Fe%obj%\posture_input.exe tools\test_posture_input.cpp %src%\City.cpp %src%\Movement.cpp %src%\Pathfinder.cpp %src%\BikeFleet.cpp %src%\CourtPlay.cpp %src%\TeachingPlan.cpp
if errorlevel 1 exit /b 1
%obj%\posture_input.exe
exit /b %errorlevel%
