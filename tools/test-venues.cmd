@echo off
setlocal
cd /d "%~dp0.."
call "%~dp0compiler-env.cmd"
if errorlevel 1 exit /b 1
set "src=Unreal\Source\Ningliu"
set "obj=.work\venue-tests"
if not exist "%obj%" mkdir "%obj%"
cl %ningliu_cxx% /MT /I%src% /Fo%obj%\ /Fe%obj%\venues.exe tools\test_venues.cpp %src%\City.cpp %src%\Movement.cpp %src%\Pathfinder.cpp
if errorlevel 1 exit /b 1
%obj%\venues.exe
exit /b %errorlevel%
