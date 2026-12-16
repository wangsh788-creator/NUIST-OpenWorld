@echo off
setlocal
cd /d "%~dp0.."
set "vcvars=%ProgramFiles(x86)%\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if defined NINGLIU_VCVARS set "vcvars=%NINGLIU_VCVARS%"
call "%vcvars%" >nul
if errorlevel 1 exit /b 1
set "src=Unreal\Source\Ningliu"
set "obj=.work\observation_hud-tests"
if not exist "%obj%" mkdir "%obj%"
cl /nologo /O2 /MT /EHsc /std:c++20 /utf-8 /W4 /WX /I%src% /Fo%obj%\ /Fe%obj%\observation_hud.exe tools\test_observation_hud.cpp %src%\City.cpp %src%\Movement.cpp %src%\TeachingPlan.cpp %src%\Pathfinder.cpp gdiplus.lib gdi32.lib user32.lib
if errorlevel 1 exit /b 1
%obj%\observation_hud.exe
exit /b %errorlevel%
