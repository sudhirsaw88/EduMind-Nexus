@echo off
setlocal
title EduMind Nexus - Launcher

REM Clear any old processes before launching
taskkill /F /IM edumind_server_old.exe >nul 2>&1
taskkill /F /IM edumind_server_v2.exe >nul 2>&1
taskkill /F /IM edumind_server_v3.exe >nul 2>&1
taskkill /F /IM edumind_server.exe >nul 2>&1
taskkill /F /IM edumind_server_tmp.exe >nul 2>&1

powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0start.ps1"
if errorlevel 1 (
    echo.
    echo EduMind Nexus could not start. See the error above.
    pause
    exit /b 1
)
endlocal
