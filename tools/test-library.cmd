@echo off
setlocal
cd /d "%~dp0.."
call "%~dp0compiler-env.cmd"
if errorlevel 1 exit /b 1
set "src=Unreal\Source\Ningliu"
set "obj=.work\library-tests"
if not exist "%obj%" mkdir "%obj%"
set "TEMP=%CD%\%obj%"
set "TMP=%TEMP%"
cl %ningliu_cxx% /MT /I%src% /Fo%obj%\ /Fe%obj%\library.exe tools\test_library.cpp %src%\City.cpp %src%\Movement.cpp %src%\BikeFleet.cpp %src%\Pathfinder.cpp %src%\TeachingPlan.cpp
if errorlevel 1 exit /b 1
%obj%\library.exe
exit /b %errorlevel%
