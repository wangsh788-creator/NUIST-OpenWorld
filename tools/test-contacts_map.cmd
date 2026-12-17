@echo off
setlocal
cd /d "%~dp0.."
call "%~dp0compiler-env.cmd"
if errorlevel 1 exit /b 1
set "src=Unreal\Source\Ningliu"
set "obj=.work\contacts_map-tests"
if not exist "%obj%" mkdir "%obj%"
cl %ningliu_cxx% /MT /WX /I%src% /Fo%obj%\ /Fe%obj%\contacts_map.exe tools\test_contacts_map.cpp %src%\City.cpp %src%\Pathfinder.cpp %src%\Movement.cpp %src%\TeachingPlan.cpp %src%\CourtPlay.cpp
if errorlevel 1 exit /b 1
%obj%\contacts_map.exe
exit /b %errorlevel%
