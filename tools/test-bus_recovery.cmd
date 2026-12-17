@echo off
setlocal
cd /d "%~dp0.."
call "%~dp0compiler-env.cmd"
if errorlevel 1 exit /b 1
set "src=Unreal\Source\Ningliu"
set "obj=.work\bus_recovery-tests"
if not exist "%obj%" mkdir "%obj%"
cl %ningliu_cxx% /MT /WX /I%src% /Fo%obj%\ /Fe%obj%\bus_recovery.exe tools\test_bus_recovery.cpp %src%\City.cpp %src%\Pathfinder.cpp %src%\Movement.cpp %src%\BikeFleet.cpp
if errorlevel 1 exit /b 1
%obj%\bus_recovery.exe
exit /b %errorlevel%
