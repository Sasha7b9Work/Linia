@echo off
setlocal
cd /d "%~dp0"

@echo.
@echo %TIME%   Building Debug and Release ...
set RESULT=0

call :BUILD_CONFIG Debug
if errorlevel 1 set RESULT=1
call :BUILD_CONFIG Release
if errorlevel 1 set RESULT=1

if "%RESULT%"=="0" goto SUCCESS
@echo %TIME%   !!!!!!!!!!!!!!! Error !!!!!!!!!!!!!!! Build Failed !!!!!!!!!!!!!
exit /b 1

:SUCCESS
@echo %TIME%   Complete
exit /b 0

:BUILD_CONFIG
@echo.
@echo %TIME%   Building %1 ...
MSBuild.exe ..\..\generated\Linia\Linia2-GUI.slnx /p:Configuration=%1 -clp:ErrorsOnly;WarningsOnly -nologo /m
if errorlevel 1 exit /b 1

if not exist "..\..\generated\Linia\Linia2\%1\Linia2.exe" (
    @echo %TIME%   %1: Linia2.exe not found in output directory
    exit /b 1
)
@echo %TIME%   %1: ..\..\generated\Linia\Linia2\%1\Linia2.exe

set "DST=..\..\generated\Linia\Linia2\%1\resources"
if exist "%DST%" rmdir "%DST%" /s /q
robocopy ..\..\..\files\resources "%DST%" /E /MT:32 /NFL
if errorlevel 8 exit /b 1

if not exist "..\..\generated\Linia\Linia2\%1\library_std.json" (
    @echo %TIME%   %1: copying library_std.json
    copy ..\..\..\files\library_std.json "..\..\generated\Linia\Linia2\%1\" >nul
)
exit /b 0