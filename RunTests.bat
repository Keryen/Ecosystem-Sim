@echo off
rem Builds the editor target and runs the EcoSim automation tests headless.
rem Usage: RunTests.bat [filter]   (default: EcoSim.Planner+EcoSim.Needs+EcoSim.Agents+EcoSim.Goals+EcoSim.Actions, the fast tests; "+" separates filters)
rem Close the editor before running: it holds the binaries.

setlocal
set ENGINE_DIR=C:\Unreal Engine\UE_5.8
set PROJECT=%~dp0EcoSimHost.uproject
set LOG_NAME=AutomationTests.log
set LOG_FILE=%~dp0Saved\Logs\%LOG_NAME%
set FILTER=EcoSim.Planner+EcoSim.Needs+EcoSim.Agents+EcoSim.Goals+EcoSim.Actions
if not "%~1"=="" set FILTER=%~1

call "%ENGINE_DIR%\Engine\Build\BatchFiles\Build.bat" EcoSimHostEditor Win64 Development -project="%PROJECT%" -WaitMutex
if errorlevel 1 (
	echo Build failed.
	exit /b 1
)

if exist "%LOG_FILE%" del "%LOG_FILE%"
"%ENGINE_DIR%\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "%PROJECT%" -ExecCmds="Automation RunTests %FILTER%; Quit" -unattended -nopause -nullrhi -NoSplash -log -LOG=%LOG_NAME%

if not exist "%LOG_FILE%" (
	echo No log written to %LOG_FILE%.
	exit /b 1
)

echo.
findstr /C:"Test Completed" "%LOG_FILE%"
findstr /C:"Automation Test Queue Empty" "%LOG_FILE%"

findstr /C:"Queue Empty 0 tests" "%LOG_FILE%" >nul
if not errorlevel 1 (
	echo.
	echo FAILED: no tests matched the filter "%FILTER%".
	exit /b 1
)

findstr /C:"Result={Fail" "%LOG_FILE%" >nul
if not errorlevel 1 (
	echo.
	echo FAILED: see %LOG_FILE%
	exit /b 1
)

echo.
echo All tests passed.
exit /b 0
