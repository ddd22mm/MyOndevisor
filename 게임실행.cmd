@echo off
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Tools\LaunchGame.ps1"
set "SOULLIKE_EXIT=%ERRORLEVEL%"
if not "%SOULLIKE_EXIT%"=="0" pause
exit /b %SOULLIKE_EXIT%
