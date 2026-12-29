@echo off
if exist "%LOCALAPPDATA%\Programs\herdr-core\hc.exe" (
 powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Tools\Herdr.ps1" -Task Build
) else (
 powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Tools\Unreal.ps1" -Task Build
)
set "SOULLIKE_EXIT=%ERRORLEVEL%"
if not "%SOULLIKE_EXIT%"=="0" pause
exit /b %SOULLIKE_EXIT%
