@echo off
setlocal
cd /d "%~dp0.."
call "%~dp0compiler-env.cmd"
if errorlevel 1 exit /b 1
set "src=Unreal\Source\Ningliu"
set "obj=.work\people-tests"
if not exist "%obj%" mkdir "%obj%"
cl %ningliu_cxx% /MT /WX /I%src% /Fo%obj%\ /Fe%obj%\people.exe tools\test-people.cpp %src%\City.cpp %src%\Movement.cpp %src%\CampusLife.cpp
if errorlevel 1 exit /b 1
%obj%\people.exe
exit /b %errorlevel%
