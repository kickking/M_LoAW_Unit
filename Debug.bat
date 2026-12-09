@echo off
setlocal

set "UE=C:\GameDev\Epic Games\UE_5.6\Engine\Binaries\Win64\UnrealEditor-Win64-DebugGame.exe"
set "PROJECT=C:\GameDev\UnrealEngine\Unreal Projects\M_LoAW_Unit\M_LoAW_Unit.uproject"

echo Checking Editor...
if not exist "%UE%" (
    echo ERROR: Editor executable not found!
    pause
    exit /b 1
)

echo Checking Project...
if not exist "%PROJECT%" (
    echo ERROR: Project file not found!
    pause
    exit /b 1
)

echo Starting DebugGame Editor...
"%UE%" "%PROJECT%" -log

echo.
echo Editor exited. Exit code: %ERRORLEVEL%
pause