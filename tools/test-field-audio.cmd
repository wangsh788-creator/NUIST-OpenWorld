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
call "%~dp0compiler-env.cmd"
if errorlevel 1 exit /b 1
cl %ningliu_cxx% /MT /WX /I. /I%src% /Fo%obj%\ /Fe%obj%\field-audio.exe tools\test_field_audio.cpp %src%\FieldSports.cpp
if errorlevel 1 exit /b 1
cd /d "%obj%"
field-audio.exe %*
exit /b %errorlevel%
