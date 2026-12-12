# EduMind Nexus - Chrome Debug Launcher
Write-Host "================================================================" -ForegroundColor Cyan
Write-Host "  EduMind Nexus - Launch Chrome with Remote Debugging (Port 9222)" -ForegroundColor Cyan
Write-Host "================================================================" -ForegroundColor Cyan
Write-Host ""

$chromePath = "C:\Program Files\Google\Chrome\Application\chrome.exe"
if (-not (Test-Path $chromePath)) {
    $chromePath = "C:\Program Files (x86)\Google\Chrome\Application\chrome.exe"
}

if (-not (Test-Path $chromePath)) {
    Write-Error "Google Chrome executable not found."
    exit 1
}

$userDataDir = Join-Path $env:TEMP "edumind_chrome"
Write-Host "Launching Chrome on debug port 9222..." -ForegroundColor Green
Start-Process -FilePath $chromePath -ArgumentList "--remote-debugging-port=9222", "--user-data-dir=`"$userDataDir`"", "http://127.0.0.1:5173"

Write-Host ""
Write-Host "----------------------------------------------------------------" -ForegroundColor Yellow
Write-Host "  INSTRUCTIONS:" -ForegroundColor Yellow
Write-Host "----------------------------------------------------------------" -ForegroundColor Yellow
Write-Host "1. In the Chrome window that opened, sign in to EduMind Nexus."
Write-Host "2. Once logged in, run the capture utility in PowerShell:"
Write-Host ""
Write-Host "     node build/capture_screenshots.js" -ForegroundColor Green
Write-Host ""
Write-Host "   The script will attach to this Chrome window, verify your"
Write-Host "   authenticated role (Student/Admin), and capture all views!"
Write-Host "----------------------------------------------------------------" -ForegroundColor Yellow
Write-Host ""
