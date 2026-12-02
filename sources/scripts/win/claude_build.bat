@echo off
rem Self-reinvoke to capture the whole build log next to this script
if "%~1" neq "_run" (
    cmd /c %~f0 _run > "%~dp0claude_build.log" 2>&1
    exit /b
)
call "C:\Program Files\Microsoft Visual Studio\18\Professional\Common7\Tools\VsDevCmd.bat" -arch=amd64
set "NoDefaultCurrentDirectoryInExePath="
set "PATH=%PATH%;C:\Program Files\CMake\bin;C:\Program Files\Microsoft Visual Studio\18\Professional\MSBuild\Current\Bin\amd64"
cd /d "%~dp0"
call build.bat