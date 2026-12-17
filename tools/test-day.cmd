@echo off
setlocal
cd /d "%~dp0.."
call "%~dp0compiler-env.cmd"
if errorlevel 1 exit /b 1
set "src=Unreal\Source\Ningliu"
set "obj=.work\day-tests"
if not exist "%obj%" mkdir "%obj%"
cl %ningliu_cxx% /MT /I%src% /Fo%obj%\ /Fe%obj%\day.exe tools\test_day.cpp %src%\City.cpp %src%\Movement.cpp %src%\BikeFleet.cpp %src%\CampusLife.cpp
if errorlevel 1 exit /b 1
%obj%\day.exe
exit /b %errorlevel%
