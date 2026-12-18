@echo off
setlocal
cd /d "%~dp0.."
call "%~dp0compiler-env.cmd"
if errorlevel 1 exit /b 1
set "src=Unreal\Source\Ningliu"
set "obj=.work\term-tests"
if not exist "%obj%" mkdir "%obj%"
cl %ningliu_cxx% /MT /WX /I%src% /Fo%obj%\ /Fe%obj%\term.exe tools\test_term.cpp %src%\Term\Semester.cpp %src%\Term\Studies.cpp %src%\Term\CampusCard.cpp %src%\Term\Societies.cpp %src%\City.cpp %src%\Movement.cpp %src%\TeachingPlan.cpp
if errorlevel 1 exit /b 1
%obj%\term.exe
exit /b %errorlevel%
