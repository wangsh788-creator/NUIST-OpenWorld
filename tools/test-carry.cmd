@echo off
setlocal
cd /d "%~dp0.."
call "%~dp0compiler-env.cmd"
if errorlevel 1 exit /b 1
set "src=Unreal\Source\Ningliu"
set "obj=.work\carry-tests"
if not exist "%obj%" mkdir "%obj%"
python tools\avatar_fixture.py
if errorlevel 1 exit /b 1
cl %ningliu_cxx% /MT /WX /I%src% /Fo%obj%\ /Fe%obj%\carry.exe tools\test_carry.cpp /I.work\carry-tests
if errorlevel 1 exit /b 1
%obj%\carry.exe
exit /b %errorlevel%
