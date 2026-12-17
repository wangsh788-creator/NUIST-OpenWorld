@echo off
setlocal
cd /d "%~dp0.."
call "%~dp0compiler-env.cmd"
if errorlevel 1 exit /b 1
set "src=Unreal\Source\Ningliu"
set "obj=.work\court-tests"
if not exist "%obj%" mkdir "%obj%"
cl %ningliu_cxx% /MT /WX /I%src% /Fo%obj%\ /Fe%obj%\court.exe tools\test_court.cpp %src%\CourtPlay.cpp
if errorlevel 1 exit /b 1
%obj%\court.exe
exit /b %errorlevel%
