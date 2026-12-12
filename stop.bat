@echo off
title EduMind Nexus - Stopper
cd /d "%~dp0"

echo Stopping EduMind Nexus servers...

taskkill /F /IM edumind_server_old.exe >nul 2>&1
taskkill /F /IM edumind_server_v2.exe >nul 2>&1
taskkill /F /IM edumind_server_v3.exe >nul 2>&1
taskkill /F /IM edumind_server.exe >nul 2>&1
taskkill /F /IM edumind_server_tmp.exe >nul 2>&1
taskkill /F /IM node.exe >nul 2>&1

echo All EduMind Nexus servers have been stopped.
timeout /t 1 /nobreak >nul
