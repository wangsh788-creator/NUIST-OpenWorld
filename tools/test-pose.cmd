@echo off
setlocal
cd /d "%~dp0.."
call "%~dp0compiler-env.cmd"
if errorlevel 1 exit /b 1
set "src=Unreal\Source\Ningliu"
set "obj=.work\pose-tests"
if not exist "%obj%" mkdir "%obj%"
if not exist ".work\carry-tests" mkdir ".work\carry-tests"
python tools\avatar_fixture.py
if errorlevel 1 exit /b 1
cl %ningliu_cxx% /MT /WX /I%src% /Fo%obj%\ /Fe%obj%\pose.exe tools\test_pose_sweep.cpp /I.work\carry-tests
if errorlevel 1 exit /b 1
%obj%\pose.exe
exit /b %errorlevel%
