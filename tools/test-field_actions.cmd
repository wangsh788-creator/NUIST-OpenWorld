@echo off
setlocal
cd /d "%~dp0.."
call "%~dp0compiler-env.cmd"
if errorlevel 1 exit /b 1
set "src=Unreal\Source\Ningliu"
set "obj=.work\field_actions-tests"
if not exist "%obj%" mkdir "%obj%"
cl %ningliu_cxx% /MT /WX /I%src% /Fo%obj%\ /Fe%obj%\field_actions.exe tools\test_field_actions.cpp %src%\City.cpp %src%\Movement.cpp %src%\TeachingPlan.cpp %src%\Pathfinder.cpp
if errorlevel 1 exit /b 1
%obj%\field_actions.exe
exit /b %errorlevel%
