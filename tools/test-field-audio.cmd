@echo off
setlocal
cd /d "%~dp0.."
set "src=Unreal\Source\Ningliu"
set "obj=.work\field-audio-tests"
if exist FieldAudio.inl (
    set "src=..\..\Unreal\Source\Ningliu"
    set "obj=."
)
if not exist "%obj%" mkdir "%obj%"
set "TMP=%CD%\%obj%"
set "TEMP=%TMP%"
set "vcvars=%ProgramFiles(x86)%\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if defined NINGLIU_VCVARS set "vcvars=%NINGLIU_VCVARS%"
call "%vcvars%" >nul
if errorlevel 1 exit /b 1
cl /nologo /O2 /MT /EHsc /std:c++20 /utf-8 /W4 /WX /I. /I%src% /Fo%obj%\ /Fe%obj%\field-audio.exe tools\test_field_audio.cpp %src%\FieldSports.cpp
if errorlevel 1 exit /b 1
cd /d "%obj%"
field-audio.exe %*
exit /b %errorlevel%
