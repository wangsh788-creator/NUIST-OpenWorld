@echo off
setlocal
cd /d "%~dp0.."
set "src=Unreal\Source\Ningliu"
set "obj=.work\traversal-tests"
set "map=Unreal\Content\Campus\assets\routes.dat"
if exist TraversalState.inl (
    set "src=stage"
    set "obj=."
    set "map=..\..\Unreal\Content\Campus\assets\routes.dat"
)
if not exist "%obj%" mkdir "%obj%"
set "TMP=%CD%\%obj%"
set "TEMP=%TMP%"
call "%~dp0compiler-env.cmd"
if errorlevel 1 exit /b 1
cl %ningliu_cxx% /MT /WX /MP3 /I%src% /Fo%obj%\ /Fe%obj%\test-traversal.exe tools\test_traversal.cpp %src%\City.cpp %src%\Movement.cpp %src%\TeachingPlan.cpp
if errorlevel 1 exit /b 1
if "%~1"=="" (
    "%obj%\test-traversal.exe" "%map%"
) else (
    "%obj%\test-traversal.exe" %*
)
exit /b %errorlevel%
