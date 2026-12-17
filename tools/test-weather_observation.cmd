@echo off
setlocal
cd /d "%~dp0.."
call "%~dp0compiler-env.cmd"
if errorlevel 1 exit /b 1
set "src=Unreal\Source\Ningliu"
set "obj=.work\weather_observation-tests"
if not exist "%obj%" mkdir "%obj%"
cl %ningliu_cxx% /MT /WX /I%src% /Fo%obj%\ /Fe%obj%\weather_observation.exe tools\test_weather_observation.cpp %src%\City.cpp %src%\Movement.cpp
if errorlevel 1 exit /b 1
%obj%\weather_observation.exe
exit /b %errorlevel%
