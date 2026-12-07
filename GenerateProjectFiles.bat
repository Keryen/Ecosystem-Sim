@echo off
rem Regenerates the Visual Studio project files for EcoSimHost.
rem Close Visual Studio and the editor before running.
rem Requires the UE_ROOT environment variable: the UE 5.8 folder that contains Engine.

if not defined UE_ROOT (
	echo UE_ROOT is not set. Set it to the UE 5.8 folder that contains Engine.
	pause
	exit /b 1
)
set "ENGINE_DIR=%UE_ROOT%"
if not exist "%ENGINE_DIR%\Engine\Build\BatchFiles\Build.bat" (
	echo UE_ROOT does not point to an engine: %ENGINE_DIR%
	pause
	exit /b 1
)
echo Using engine at %ENGINE_DIR%

set PROJECT=%~dp0EcoSimHost.uproject

call "%ENGINE_DIR%\Engine\Build\BatchFiles\Build.bat" -projectfiles -project="%PROJECT%" -game -engine
if errorlevel 1 (
	echo Project file generation failed.
	pause
	exit /b 1
)

echo Done.
pause
