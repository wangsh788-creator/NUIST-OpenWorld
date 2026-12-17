@echo off
setlocal
cd /d "%~dp0.."
set "vcvars=%NINGLIU_VCVARS%"
set "vswhere=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not defined vcvars if exist "%vswhere%" (
    for /f "usebackq delims=" %%V in (`"%vswhere%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "vcvars=%%V\VC\Auxiliary\Build\vcvars64.bat"
)
if not exist "%vcvars%" (
    echo Set NINGLIU_VCVARS to the full path of vcvars64.bat.
    exit /b 1
)
call "%vcvars%" >nul
if errorlevel 1 exit /b 1
set "src=Unreal\Source\Ningliu"
set "obj=.work\frames-tests"
if not exist "%obj%" mkdir "%obj%"
set "PYTHONUTF8=1"
set "PYTHONPATH=%CD%\.work\py;%CD%\tools"
python -B tools\check_mingde_shop.py
if errorlevel 1 exit /b 1
python -B tools\check_oufang.py
if errorlevel 1 exit /b 1
python -B tools\check_wenzheng_tower.py
if errorlevel 1 exit /b 1
python -B tools\check_changwang.py
if errorlevel 1 exit /b 1
python -B tools\check_east_hall.py
if errorlevel 1 exit /b 1
python -B tools\check_qinyuan.py
if errorlevel 1 exit /b 1
python -B tools\check_river_facades.py
if errorlevel 1 exit /b 1
cl /nologo /O2 /MT /EHsc /std:c++20 /utf-8 /W4 /WX /I%src% /Fo%obj%\ /Fe%obj%\frames.exe tools\test_frames.cpp %src%\City.cpp %src%\Movement.cpp
if errorlevel 1 exit /b 1
%obj%\frames.exe
if errorlevel 1 exit /b 1
cl /nologo /O2 /MT /EHsc /std:c++20 /utf-8 /W4 /WX /I%src% /Fo%obj%\ /Fe%obj%\stand.exe tools\test_stand.cpp %obj%\City.obj %obj%\Movement.obj
if errorlevel 1 exit /b 1
%obj%\stand.exe
if errorlevel 1 exit /b 1
cl /nologo /O2 /MT /EHsc /std:c++20 /utf-8 /W4 /WX /I%src% /Fo%obj%\ /Fe%obj%\east-street.exe tools\test_east_street.cpp %obj%\City.obj %obj%\Movement.obj
if errorlevel 1 exit /b 1
%obj%\east-street.exe
if errorlevel 1 exit /b 1
for %%G in (wenyuan_gate changwang) do (
    cl /nologo /O2 /MT /EHsc /std:c++20 /utf-8 /W4 /WX /I%src% /Fo%obj%\ /Fe%obj%\%%G.exe tools\test_%%G.cpp %obj%\City.obj %obj%\Movement.obj
    if errorlevel 1 exit /b 1
    %obj%\%%G.exe
    if errorlevel 1 exit /b 1
)
cl /nologo /O2 /MT /EHsc /std:c++20 /utf-8 /W4 /WX /I%src% /Fo%obj%\ /Fe%obj%\lotus.exe tools\test_lotus_walk.cpp %obj%\City.obj %obj%\Movement.obj %src%\Pathfinder.cpp
if errorlevel 1 exit /b 1
%obj%\lotus.exe
if errorlevel 1 exit /b 1
cl /nologo /O2 /MT /EHsc /std:c++20 /utf-8 /W4 /WX /I%src% /Fo%obj%\ /Fe%obj%\lane.exe tools\test_qinyuan_lane.cpp %obj%\City.obj %obj%\Movement.obj %obj%\Pathfinder.obj
if errorlevel 1 exit /b 1
%obj%\lane.exe
if errorlevel 1 exit /b 1
cl /nologo /O2 /MT /EHsc /std:c++20 /utf-8 /W4 /WX /I%src% /Fo%obj%\ /Fe%obj%\central.exe tools\test_central_walk.cpp %obj%\City.obj %obj%\Movement.obj %obj%\Pathfinder.obj
if errorlevel 1 exit /b 1
%obj%\central.exe
if errorlevel 1 exit /b 1
cl /nologo /O2 /MT /EHsc /std:c++20 /utf-8 /W4 /WX /I%src% /Fo%obj%\ /Fe%obj%\central_life.exe tools\test_central_life.cpp %obj%\City.obj %obj%\Movement.obj %src%\BikeFleet.cpp %src%\CampusLife.cpp
if errorlevel 1 exit /b 1
%obj%\central_life.exe
exit /b %errorlevel%
