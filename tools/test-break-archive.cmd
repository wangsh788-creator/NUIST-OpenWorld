@echo off
setlocal
cd /d "%~dp0.."
call "%~dp0compiler-env.cmd"
if errorlevel 1 exit /b 1
set "src=Unreal\Source\Ningliu"
set "obj=.work\break-archive-tests"
if not exist "%obj%" mkdir "%obj%"
cl %ningliu_cxx% /MT /WX /I%src% /Fo%obj%\ /Fe%obj%\break_archive.exe tools\test_break_archive.cpp %src%\City.cpp %src%\Movement.cpp
if errorlevel 1 exit /b 1
%obj%\break_archive.exe
exit /b %errorlevel%
