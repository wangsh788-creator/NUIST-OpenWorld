@echo off
setlocal
cd /d "%~dp0.."
call "%~dp0compiler-env.cmd"
if errorlevel 1 exit /b 1
set "src=Unreal\Source\Ningliu"
set "obj=.work\score-tests"
if not exist "%obj%" mkdir "%obj%"
set "TEMP=%CD%\%obj%"
set "TMP=%TEMP%"
cl %ningliu_cxx% /MT /WX /I%src% /Fo%obj%\ /Fe%obj%\score.exe tools\test_score.cpp %src%\CourtPlay.cpp
if errorlevel 1 exit /b 1
%obj%\score.exe
exit /b %errorlevel%
