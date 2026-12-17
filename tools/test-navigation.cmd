@echo off
setlocal
cd /d "%~dp0.."
call "%~dp0compiler-env.cmd"
if errorlevel 1 exit /b 1
set "src=Unreal\Source\Ningliu"
set "obj=.work\navigation-tests"
if not exist "%obj%" mkdir "%obj%"
set "compiler=cl %ningliu_cxx% /MT /I%src% /Fo%obj%\"
%compiler% /Fe%obj%\navigation.exe tools\test_navigation.cpp %src%\Pathfinder.cpp %src%\City.cpp
if errorlevel 1 exit /b 1
%obj%\navigation.exe
if errorlevel 1 exit /b 1
%compiler% /Fe%obj%\parkride.exe tools\test_parkride.cpp %obj%\Pathfinder.obj %obj%\City.obj
if errorlevel 1 exit /b 1
%obj%\parkride.exe
if errorlevel 1 exit /b 1
%compiler% /Fe%obj%\shuttle.exe tools\test_shuttle.cpp %src%\CampusLife.cpp %src%\Movement.cpp %obj%\City.obj
if errorlevel 1 exit /b 1
%obj%\shuttle.exe
exit /b %errorlevel%
