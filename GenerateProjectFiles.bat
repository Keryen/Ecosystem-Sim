@echo off
rem Regenerates the Visual Studio project files for EcoSimHost.
rem Close Visual Studio and the editor before running.

set ENGINE_DIR=C:\Unreal Engine\UE_5.8
set PROJECT=%~dp0EcoSimHost.uproject

call "%ENGINE_DIR%\Engine\Build\BatchFiles\Build.bat" -projectfiles -project="%PROJECT%" -game -engine
if errorlevel 1 (
	echo Project file generation failed.
	pause
	exit /b 1
)

echo Done.
pause
