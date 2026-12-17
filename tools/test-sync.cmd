@echo off
setlocal
cd /d "%~dp0.."
call "%~dp0compiler-env.cmd"
if errorlevel 1 exit /b 1
set "src=Unreal\Source\Ningliu"
set "obj=.work\sync-tests"
if not exist "%obj%" mkdir "%obj%"
cl %ningliu_cxx% /MT /WX /I%src% /Fo%obj%\ /Fe%obj%\sync.exe tools\test_sync.cpp %src%\City.cpp %src%\Movement.cpp %src%\CourtPlay.cpp
if errorlevel 1 exit /b 1
%obj%\sync.exe
exit /b %errorlevel%
