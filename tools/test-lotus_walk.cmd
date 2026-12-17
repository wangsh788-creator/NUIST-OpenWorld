@echo off
setlocal
cd /d "%~dp0.."
call "%~dp0compiler-env.cmd"
if errorlevel 1 exit /b 1
set "src=Unreal\Source\Ningliu"
set "obj=.work\lotus-tests"
if not exist "%obj%" mkdir "%obj%"
cl %ningliu_cxx% /MT /WX /MP3 /I%src% /Fo%obj%\ /Fe%obj%\lotus.exe tools\test_lotus_walk.cpp %src%\City.cpp %src%\Movement.cpp %src%\Pathfinder.cpp
if errorlevel 1 exit /b 1
%obj%\lotus.exe %*
exit /b %errorlevel%
