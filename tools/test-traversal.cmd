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
set "vcvars=%ProgramFiles(x86)%\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if defined NINGLIU_VCVARS set "vcvars=%NINGLIU_VCVARS%"
call "%vcvars%" >nul
if errorlevel 1 exit /b 1
cl /nologo /O2 /MT /EHsc /std:c++20 /utf-8 /W4 /WX /MP3 /I%src% /Fo%obj%\ /Fe%obj%\test-traversal.exe tools\test_traversal.cpp %src%\City.cpp %src%\Movement.cpp %src%\TeachingPlan.cpp
if errorlevel 1 exit /b 1
if "%~1"=="" (
    "%obj%\test-traversal.exe" "%map%"
) else (
    "%obj%\test-traversal.exe" %*
)
exit /b %errorlevel%
