@echo off
setlocal
cd /d "%~dp0.."
call "%~dp0compiler-env.cmd"
if errorlevel 1 exit /b 1
set "src=Unreal\Source\Ningliu"
set "obj=.work\oufang-tests"
if not exist "%obj%" mkdir "%obj%"
set "compile=cl %ningliu_cxx% /MT /WX /MP3 /I%src% /Fo%obj%\"
%compile% /Fe%obj%\exterior.exe tools\test_oufang.cpp %src%\City.cpp %src%\Movement.cpp
if errorlevel 1 exit /b 1
%obj%\exterior.exe %*
if errorlevel 1 exit /b 1
%compile% /Fe%obj%\inside.exe tools\test_oufang_inside.cpp %src%\TeachingPlan.cpp %src%\Pathfinder.cpp %obj%\City.obj %obj%\Movement.obj
if errorlevel 1 exit /b 1
%obj%\inside.exe %*
if errorlevel 1 exit /b 1
%compile% /Fe%obj%\changwang.exe tools\test_changwang_inside.cpp %obj%\TeachingPlan.obj %obj%\City.obj %obj%\Movement.obj
if errorlevel 1 exit /b 1
%obj%\changwang.exe %*
exit /b %errorlevel%
