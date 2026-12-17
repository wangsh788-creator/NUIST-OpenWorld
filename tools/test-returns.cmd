@echo off
setlocal
cd /d "%~dp0.."
call "%~dp0compiler-env.cmd"
if errorlevel 1 exit /b 1
set "src=Unreal\Source\Ningliu"
set "obj=.work\return-tests"
if not exist "%obj%" mkdir "%obj%"
cl %ningliu_cxx% /MT /I%src% /Fo%obj%\ /Fe%obj%\returns.exe tools\test_returns.cpp %src%\City.cpp %src%\Movement.cpp %src%\Pathfinder.cpp %src%\BikeFleet.cpp
if errorlevel 1 exit /b 1
%obj%\returns.exe
exit /b %errorlevel%
