@echo off
setlocal
cd /d "%~dp0.."
set "vcvars=%ProgramFiles(x86)%\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if defined NINGLIU_VCVARS set "vcvars=%NINGLIU_VCVARS%"
call "%vcvars%" >nul
if errorlevel 1 exit /b 1
set "src=Unreal\Source\Ningliu"
set "obj=.work\waterfront-tests"
if not exist "%obj%" mkdir "%obj%"
set "PYTHONPATH=.work\py;%PYTHONPATH%"
python -B tools\waterfront_fixture.py Play\assets "%obj%\probes.txt"
if errorlevel 1 exit /b 1
cl /nologo /O2 /MT /EHsc /std:c++20 /utf-8 /W4 /WX /I%src% /Fo%obj%\ /Fe%obj%\waterfront.exe tools\test_waterfront.cpp %src%\City.cpp %src%\Movement.cpp %src%\Pathfinder.cpp %src%\BikeFleet.cpp
if errorlevel 1 exit /b 1
%obj%\waterfront.exe Unreal\Content\Campus\assets\routes.dat "%obj%\probes.txt"
exit /b %errorlevel%
