@echo off
setlocal
cd /d "%~dp0"

if "%~1"=="" goto MAKE
if /I "%~1"=="build" goto MAKE_AND_BUILD
if /I "%~1"=="edit" goto EDIT
goto HINT

:MAKE_AND_BUILD
call :MAKE
if errorlevel 1 goto EXIT
call build.bat
goto EXIT

:MAKE
@echo.
@echo %TIME%   Configuring Visual Studio project ...
cd ..\..
if exist "generated\Linia" rmdir "generated\Linia" /s /q
cd scripts\win
cmake ../../CMakeLists.txt -B../../generated/Linia -G "Visual Studio 18 2026" -A x64
if errorlevel 1 (
    @echo %TIME%   !!! CMake configure failed !!!
    exit /b 1
)
@echo %TIME%   Complete
exit /b 0

:EDIT
start ..\..\generated\Linia\Linia2-GUI.slnx
goto EXIT

:HINT
echo.
echo Using:
echo       make.bat          - configure Visual Studio project
echo       make.bat build    - configure and build Debug and Release
echo       make.bat edit     - open solution in Visual Studio
echo.

:EXIT
exit /b