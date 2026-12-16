@echo off
setlocal
cd /d "%~dp0.."
set "vcvars=%ProgramFiles(x86)%\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if defined NINGLIU_VCVARS set "vcvars=%NINGLIU_VCVARS%"
call "%vcvars%" >nul
if errorlevel 1 exit /b 1
set "src=Unreal\Source\Ningliu"
set "obj=.work\navigation-tests"
if not exist "%obj%" mkdir "%obj%"
set "compiler=cl /nologo /O2 /MT /EHsc /std:c++20 /utf-8 /W4 /I%src% /Fo%obj%\"
%compiler% /Fe%obj%\navigation.exe tools\test_navigation.cpp %src%\Pathfinder.cpp %src%\City.cpp
if errorlevel 1 exit /b 1
%obj%\navigation.exe
if errorlevel 1 exit /b 1
%compiler% /Fe%obj%\parkride.exe tools\test_parkride.cpp %obj%\Pathfinder.obj %obj%\City.obj
if errorlevel 1 exit /b 1
%obj%\parkride.exe
if errorlevel 1 exit /b 1
%compiler% /Fe%obj%\shuttle.exe tools\test_shuttle.cpp %src%\CampusLife.cpp %src%\Movement.cpp %obj%\City.obj
if errorlevel 1 exit /b 1
%obj%\shuttle.exe
exit /b %errorlevel%
