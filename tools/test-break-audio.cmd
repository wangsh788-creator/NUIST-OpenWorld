@echo off
setlocal
cd /d "%~dp0.."
call "%~dp0compiler-env.cmd"
if errorlevel 1 exit /b 1
set "src=Unreal\Source\Ningliu"
set "obj=.work\break-audio-tests"
if not exist "%obj%" mkdir "%obj%"
cl %ningliu_cxx% /MT /WX /I%src% /Fo%obj%\ /Fe%obj%\break-audio.exe tools\test_break_audio.cpp
if errorlevel 1 exit /b 1
%obj%\break-audio.exe
exit /b %errorlevel%
