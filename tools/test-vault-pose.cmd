@echo off
setlocal
cd /d "%~dp0.."
set "vcvars=%ProgramFiles(x86)%\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if defined NINGLIU_VCVARS set "vcvars=%NINGLIU_VCVARS%"
set "src=Unreal\Source\Ningliu"
set "obj=.work\vault-pose-tests"
set "tools=tools"
if exist "stage\VaultPose.h" if exist "VaultPose.h" (
  set "src=stage"
  set "tools=..\..\tools"
)
if not exist "%obj%" mkdir "%obj%"
if not exist ".work\carry-tests" mkdir ".work\carry-tests"
set "TMP=%CD%\%obj%"
set "TEMP=%TMP%"
call "%vcvars%" >nul
if errorlevel 1 exit /b 1
python "%tools%\avatar_fixture.py"
if errorlevel 1 exit /b 1
cl /nologo /O2 /MT /EHsc /std:c++20 /utf-8 /W4 /WX /I%src% /I%tools% /I.work\carry-tests /Fo%obj%\ /Fe%obj%\vault-pose.exe tools\test_vault_pose.cpp
if errorlevel 1 exit /b 1
%obj%\vault-pose.exe %*
exit /b %errorlevel%
