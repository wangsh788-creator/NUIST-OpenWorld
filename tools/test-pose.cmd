@echo off
setlocal
cd /d "%~dp0.."
set "vcvars=%ProgramFiles(x86)%\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if defined NINGLIU_VCVARS set "vcvars=%NINGLIU_VCVARS%"
call "%vcvars%" >nul
if errorlevel 1 exit /b 1
set "src=Unreal\Source\Ningliu"
set "obj=.work\pose-tests"
if not exist "%obj%" mkdir "%obj%"
if not exist ".work\carry-tests" mkdir ".work\carry-tests"
python tools\avatar_fixture.py
if errorlevel 1 exit /b 1
cl /nologo /O2 /MT /EHsc /std:c++20 /utf-8 /W4 /WX /I%src% /Fo%obj%\ /Fe%obj%\pose.exe tools\test_pose_sweep.cpp /I.work\carry-tests
if errorlevel 1 exit /b 1
%obj%\pose.exe
exit /b %errorlevel%
