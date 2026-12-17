@echo off
setlocal
cd /d "%~dp0.."
call "%~dp0compiler-env.cmd"
if errorlevel 1 exit /b 1
set "src=Unreal\Source\Ningliu"
set "obj=.work\observation_hud-tests"
if not exist "%obj%" mkdir "%obj%"
cl %ningliu_cxx% /MT /WX /I%src% /Fo%obj%\ /Fe%obj%\observation_hud.exe tools\test_observation_hud.cpp %src%\City.cpp %src%\Movement.cpp %src%\TeachingPlan.cpp %src%\Pathfinder.cpp gdiplus.lib gdi32.lib user32.lib
if errorlevel 1 exit /b 1
%obj%\observation_hud.exe
exit /b %errorlevel%
