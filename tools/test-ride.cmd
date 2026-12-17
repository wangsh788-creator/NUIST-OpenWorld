@echo off
setlocal
cd /d "%~dp0.."
call "%~dp0compiler-env.cmd"
if errorlevel 1 exit /b 1
set "src=Unreal\Source\Ningliu"
set "obj=.work\ride-tests"
if not exist "%obj%" mkdir "%obj%"
python tools\ride_fixture.py "%obj%"
if errorlevel 1 exit /b 1
cl %ningliu_cxx% /MT /WX /I%src% /I%obj% /Itools /Fo%obj%\ /Fe%obj%\ride.exe tools\test_ride.cpp %src%\City.cpp %src%\Movement.cpp
if errorlevel 1 exit /b 1
%obj%\ride.exe
exit /b %errorlevel%
