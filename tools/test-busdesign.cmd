@echo off
setlocal
cd /d "%~dp0.."
call "%~dp0compiler-env.cmd"
if errorlevel 1 exit /b 1
set "src=Unreal\Source\Ningliu"
set "obj=.work\busdesign-tests"
if not exist "%obj%" mkdir "%obj%"
cl %ningliu_cxx% /MT /WX /I%src% /Fo%obj%\ /Fe%obj%\busdesign.exe tools\test_busdesign.cpp %src%\City.cpp %src%\Movement.cpp %src%\Pathfinder.cpp %src%\BikeFleet.cpp
if errorlevel 1 exit /b 1
%obj%\busdesign.exe
exit /b %errorlevel%
