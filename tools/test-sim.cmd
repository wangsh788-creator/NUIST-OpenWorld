@echo off
setlocal
cd /d "%~dp0.."
call "%~dp0compiler-env.cmd"
if errorlevel 1 exit /b 1
if not exist .work\sim mkdir .work\sim
set src=Unreal\Source\Ningliu
cl %ningliu_cxx% /I%src% /Fo.work\sim\ /Fe.work\sim\sim.exe tools\sim_test.cpp %src%\City.cpp %src%\Movement.cpp
if errorlevel 1 exit /b 1
.work\sim\sim.exe
exit /b %errorlevel%
