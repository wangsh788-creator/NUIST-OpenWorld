@echo off
setlocal
cd /d "%~dp0.."
call "%~dp0compiler-env.cmd"
if errorlevel 1 exit /b 1
set "src=Unreal\Source\Ningliu"
set "obj=.work\posture_hud-tests"
if not exist "%obj%" mkdir "%obj%"
cl %ningliu_cxx% /MT /WX /I%src% /Fo%obj%\ /Fe%obj%\posture_hud.exe tools\test_posture_hud.cpp
if errorlevel 1 exit /b 1
%obj%\posture_hud.exe
exit /b %errorlevel%
