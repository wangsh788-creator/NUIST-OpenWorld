@echo off
setlocal
cd /d "%~dp0.."
call "%~dp0compiler-env.cmd"
if errorlevel 1 exit /b 1
set "src=Unreal\Source\Ningliu"
set "obj=.work\bag-tests"
if not exist "%obj%" mkdir "%obj%"
cl %ningliu_cxx% /MT /WX /I%src% /Fo%obj%\ /Fe%obj%\bag.exe tools\test_bag.cpp /DNL_CARRY_INTEGRATION
if errorlevel 1 exit /b 1
%obj%\bag.exe
exit /b %errorlevel%
