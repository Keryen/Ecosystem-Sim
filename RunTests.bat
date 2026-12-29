@echo off
rem Builds the editor target and runs the EcoSim automation tests headless.
rem Usage: RunTests.bat [filter]   (default: EcoSim.Planner+EcoSim.Needs+EcoSim.Agents+EcoSim.Goals+EcoSim.Actions+EcoSim.Targets+EcoSim.Locomotion, the fast tests; "+" separates filters)
rem The default leaves out EcoSim.Scenarios (one rabbit in a world, for up to 30 simulated minutes) and EcoSim.Benchmark; the filter EcoSim runs everything.
rem Close the editor before running: it holds the binaries.
rem Requires the UE_ROOT environment variable: the UE 5.9 folder that contains Engine.

setlocal
if not defined UE_ROOT (
	echo UE_ROOT is not set. Set it to the UE 5.9 folder that contains Engine.
	exit /b 1
)
set "ENGINE_DIR=%UE_ROOT%"
if not exist "%ENGINE_DIR%\Engine\Build\BatchFiles\Build.bat" (
	echo UE_ROOT does not point to an engine: %ENGINE_DIR%
	exit /b 1
)

set PROJECT=%~dp0EcoSimHost.uproject
set LOG_NAME=AutomationTests.log
set LOG_FILE=%~dp0Saved\Logs\%LOG_NAME%
set FILTER=EcoSim.Planner+EcoSim.Needs+EcoSim.Agents+EcoSim.Goals+EcoSim.Actions+EcoSim.Targets+EcoSim.Locomotion
if not "%~1"=="" set FILTER=%~1

call "%ENGINE_DIR%\Engine\Build\BatchFiles\Build.bat" EcoSimHostEditor Win64 Development -project="%PROJECT%" -WaitMutex
if errorlevel 1 (
	echo Build failed.
	exit /b 1
)

if exist "%LOG_FILE%" del "%LOG_FILE%"
rem The home screen is off because it makes a web request, and a warning about it in the log fails whichever test is running.
"%ENGINE_DIR%\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "%PROJECT%" -ExecCmds="Automation RunTests %FILTER%; Quit" -unattended -nopause -nullrhi -NoSplash -dpcvars=HomeScreen.EnableHomeScreen=0 -log -LOG=%LOG_NAME%
set EDITOR_EXIT=%ERRORLEVEL%

if not exist "%LOG_FILE%" (
	echo No log written to %LOG_FILE%.
	exit /b 1
)

echo.
findstr /L /C:"Test Completed" "%LOG_FILE%"

rem A run passes only when the editor found tests, reported each one as a success and shut down cleanly.
rem A crash or fatal error before the end leaves out the final line and some results, so it fails too.
findstr /L /C:"No automation tests matched" "%LOG_FILE%" >nul
if not errorlevel 1 (
	echo.
	echo FAILED: no tests matched the filter "%FILTER%".
	exit /b 1
)

set FOUND=0
for /f "tokens=*" %%L in ('findstr /L /C:"automation tests based on" "%LOG_FILE%"') do set FOUND_LINE=%%L
if defined FOUND_LINE set FOUND_LINE=%FOUND_LINE:*Found =%
if defined FOUND_LINE for /f "tokens=1" %%N in ("%FOUND_LINE%") do set FOUND=%%N
set PASSED=0
for /f "tokens=*" %%S in ('findstr /L /C:"Result={Success" "%LOG_FILE%"') do set /a PASSED+=1

findstr /L /C:"**** TEST COMPLETE. EXIT CODE: 0 ****" "%LOG_FILE%" >nul
set CLEAN_END=%ERRORLEVEL%

echo.
echo %PASSED% of %FOUND% tests passed.
if not "%EDITOR_EXIT%"=="0" goto Failed
if not "%CLEAN_END%"=="0" goto Failed
if "%FOUND%"=="0" goto Failed
if not "%PASSED%"=="%FOUND%" goto Failed

echo All tests passed.
exit /b 0

:Failed
echo FAILED: see %LOG_FILE% (editor exit code %EDITOR_EXIT%).
exit /b 1
