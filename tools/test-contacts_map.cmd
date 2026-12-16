@echo off
setlocal
cd /d "%~dp0.."
set "vcvars=%ProgramFiles(x86)%\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if defined NINGLIU_VCVARS set "vcvars=%NINGLIU_VCVARS%"
call "%vcvars%" >nul
if errorlevel 1 exit /b 1
set "src=Unreal\Source\Ningliu"
set "obj=.work\contacts_map-tests"
if not exist "%obj%" mkdir "%obj%"
cl /nologo /O2 /MT /EHsc /std:c++20 /utf-8 /W4 /WX /I%src% /Fo%obj%\ /Fe%obj%\contacts_map.exe tools\test_contacts_map.cpp %src%\City.cpp %src%\Pathfinder.cpp %src%\Movement.cpp %src%\TeachingPlan.cpp %src%\CourtPlay.cpp
if errorlevel 1 exit /b 1
%obj%\contacts_map.exe
exit /b %errorlevel%
