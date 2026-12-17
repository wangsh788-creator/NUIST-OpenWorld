@echo off
setlocal
cd /d "%~dp0.."
call "%~dp0compiler-env.cmd"
if errorlevel 1 exit /b 1
set "src=Unreal\Source\Ningliu"
set "obj=.work\response-tests"
if not exist "%obj%" mkdir "%obj%"
cl %ningliu_cxx% /MT /WX /I%src% /Fo%obj%\ /Fe%obj%\response.exe tools\test_response.cpp %src%\CampusAction.cpp %src%\CampusResponse.cpp %src%\City.cpp %src%\Movement.cpp %src%\TeachingPlan.cpp
if errorlevel 1 exit /b 1
%obj%\response.exe
exit /b %errorlevel%
