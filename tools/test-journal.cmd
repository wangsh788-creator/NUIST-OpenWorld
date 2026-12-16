@echo off
setlocal
cd /d "%~dp0.."
set "vcvars=%ProgramFiles(x86)%\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if defined NINGLIU_VCVARS set "vcvars=%NINGLIU_VCVARS%"
call "%vcvars%" >nul
if errorlevel 1 exit /b 1
set "src=Unreal\Source\Ningliu"
set "obj=.work\journal-tests"
if not exist "%obj%" mkdir "%obj%"
set "TEMP=%CD%\%obj%"
set "TMP=%TEMP%"
cl /nologo /O2 /MT /EHsc /std:c++20 /utf-8 /W4 /WX /I%src% /Itools /DNINGLIU_JOURNAL_MAP /Fo%obj%\ /Fe%obj%\journal.exe tools\test_journal.cpp %src%\City.cpp %src%\Movement.cpp
if errorlevel 1 exit /b 1
%obj%\journal.exe
exit /b %errorlevel%
