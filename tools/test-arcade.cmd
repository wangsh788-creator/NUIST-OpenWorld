@echo off
setlocal
cd /d "%~dp0.."
call "%~dp0compiler-env.cmd"
if errorlevel 1 exit /b 1
set "src=Unreal\Source\Ningliu"
set "obj=.work\arcade-tests"
if not exist "%obj%" mkdir "%obj%"
cl %ningliu_cxx% /MT /WX /I%src% /Fo%obj%\ /Fe%obj%\arcade.exe tools\test_arcade.cpp %src%\City.cpp %src%\Movement.cpp %src%\Arcade\FreeKit.cpp %src%\Arcade\Rig.cpp
if errorlevel 1 exit /b 1
%obj%\arcade.exe
exit /b %errorlevel%
