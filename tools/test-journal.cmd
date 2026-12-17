@echo off
setlocal
cd /d "%~dp0.."
call "%~dp0compiler-env.cmd"
if errorlevel 1 exit /b 1
set "src=Unreal\Source\Ningliu"
set "obj=.work\journal-tests"
if not exist "%obj%" mkdir "%obj%"
set "TEMP=%CD%\%obj%"
set "TMP=%TEMP%"
cl %ningliu_cxx% /MT /WX /I%src% /Itools /DNINGLIU_JOURNAL_MAP /Fo%obj%\ /Fe%obj%\journal.exe tools\test_journal.cpp %src%\City.cpp %src%\Movement.cpp
if errorlevel 1 exit /b 1
%obj%\journal.exe
exit /b %errorlevel%
