@echo off
setlocal
cd /d "%~dp0.."
call "%~dp0compiler-env.cmd"
if errorlevel 1 exit /b 1
set "src=Unreal\Source\Ningliu"
set "obj=.work\observation_map-tests"
if not exist "%obj%" mkdir "%obj%"
cl %ningliu_cxx% /MT /WX /I%src% /Fo%obj%\ /Fe%obj%\observation_map.exe tools\test_observation_map.cpp %src%\City.cpp %src%\Movement.cpp %src%\TeachingPlan.cpp %src%\Pathfinder.cpp
if errorlevel 1 exit /b 1
%obj%\observation_map.exe Unreal\Content\Campus\assets\routes.dat
exit /b %errorlevel%
