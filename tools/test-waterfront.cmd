@echo off
setlocal
cd /d "%~dp0.."
call "%~dp0compiler-env.cmd"
if errorlevel 1 exit /b 1
set "src=Unreal\Source\Ningliu"
set "obj=.work\waterfront-tests"
if not exist "%obj%" mkdir "%obj%"
set "PYTHONPATH=.work\py;%PYTHONPATH%"
python -B tools\waterfront_fixture.py Play\assets "%obj%\probes.txt"
if errorlevel 1 exit /b 1
cl %ningliu_cxx% /MT /WX /I%src% /Fo%obj%\ /Fe%obj%\waterfront.exe tools\test_waterfront.cpp %src%\City.cpp %src%\Movement.cpp %src%\Pathfinder.cpp %src%\BikeFleet.cpp
if errorlevel 1 exit /b 1
%obj%\waterfront.exe Unreal\Content\Campus\assets\routes.dat "%obj%\probes.txt"
exit /b %errorlevel%
