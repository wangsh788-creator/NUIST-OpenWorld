@echo off
setlocal
cd /d "%~dp0.."
set "guide=%CD%\Unreal\Source\Ningliu"
set "src=%guide%"
set "out=%CD%\.work\handbook-tests"
set "map=%CD%\Unreal\Content\Campus\assets\routes.dat"
set "test=%CD%\tools"
if exist "CampusHandbook.h" (
    set "guide=%CD%"
    set "src=%CD%\..\..\Unreal\Source\Ningliu"
    set "out=%CD%"
    set "map=%CD%\..\..\Unreal\Content\Campus\assets\routes.dat"
)
if not exist "%out%" mkdir "%out%"
cd /d "%out%"
set "TEMP=%CD%"
set "TMP=%CD%"
set "vcvars=%ProgramFiles(x86)%\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if defined NINGLIU_VCVARS set "vcvars=%NINGLIU_VCVARS%"
call "%vcvars%" >nul
if errorlevel 1 exit /b 1
set "flags=/nologo /O2 /MT /EHsc /std:c++20 /utf-8 /W4 /WX"
cl %flags% /I"%guide%" /I"%src%" "%test%\test_handbook_input.cpp" "%src%\FieldSports.cpp" "%src%\Movement.cpp" "%src%\City.cpp" "%src%\Pathfinder.cpp" /Fe:handbook-input.exe
if errorlevel 1 exit /b 2
handbook-input.exe "%map%"
if errorlevel 1 exit /b 3
cl %flags% /I"%guide%" "%test%\test_handbook_hud.cpp" /Fe:handbook-hud.exe
if errorlevel 1 exit /b 4
handbook-hud.exe %*
if errorlevel 1 exit /b 5
exit /b 0
