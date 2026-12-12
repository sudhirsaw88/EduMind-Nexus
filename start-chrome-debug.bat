@echo off
title EduMind Nexus - Chrome Debug Launcher
echo ================================================================
echo   EduMind Nexus - Launch Chrome with Remote Debugging (Port 9222)
echo ================================================================
echo.
echo Launching Chrome...
start "" "C:\Program Files\Google\Chrome\Application\chrome.exe" --remote-debugging-port=9222 --user-data-dir="%TEMP%\edumind_chrome" http://127.0.0.1:5173

echo.
echo ----------------------------------------------------------------
echo   INSTRUCTIONS:
echo ----------------------------------------------------------------
echo 1. In the Chrome window that just opened, log in to EduMind Nexus.
echo 2. Once logged in, run the following command in terminal:
echo.
echo      node build/capture_screenshots.js
echo.
echo    The script will automatically detect your authenticated session,
echo    verify your role (Student/Admin), and capture all screenshots!
echo ----------------------------------------------------------------
echo.
pause
