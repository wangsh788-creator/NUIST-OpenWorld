@echo off
setlocal
cd /d "%~dp0.."
call "%~dp0compiler-env.cmd"
if errorlevel 1 exit /b 1
set "src=Unreal\Source\Ningliu"
set "obj=.work\academy-tests"
if not exist "%obj%" mkdir "%obj%"
cl %ningliu_cxx% /MT /I%src% /Fo%obj%\ /Fe%obj%\academy.exe tools\test_academy.cpp %src%\City.cpp %src%\Movement.cpp %src%\BikeFleet.cpp %src%\Pathfinder.cpp %src%\TeachingPlan.cpp
if errorlevel 1 exit /b 1
%obj%\academy.exe
exit /b %errorlevel%
