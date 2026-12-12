$ErrorActionPreference = "Stop"

$projectRoot = $PSScriptRoot
$frontendRoot = Join-Path $projectRoot "frontend"
$backendExe = Join-Path $projectRoot "build\edumind_server.exe"
$frontendDependencies = Join-Path $frontendRoot "node_modules"

function Test-BackendReady {
    try {
        $health = Invoke-RestMethod -Uri "http://127.0.0.1:8080/api/health" -TimeoutSec 2
        return $health.status -eq "ok" -and $health.service -eq "EduMind AI API"
    } catch {
        return $false
    }
}

function Test-FrontendReady {
    try {
        $page = Invoke-WebRequest -Uri "http://127.0.0.1:5173/" -UseBasicParsing -TimeoutSec 2
        return $page.Content -match "<title>\s*EduMind Nexus"
    } catch {
        return $false
    }
}

function Wait-ForService($readyCheck, $serviceName) {
    for ($attempt = 0; $attempt -lt 30; $attempt++) {
        if (& $readyCheck) {
            return
        }
        Start-Sleep -Milliseconds 500
    }
    throw "$serviceName did not become ready. Check its service console for the startup error."
}

try {
    if (-not (Test-Path $backendExe)) {
        throw "Backend executable not found: $backendExe"
    }
    if (-not (Test-Path $frontendDependencies)) {
        throw "Frontend dependencies are missing. Run npm.cmd install in the frontend folder first."
    }

    # Always ensure fresh backend binary is launched by clearing old processes
    Get-Process | Where-Object { $_.Name -match "edumind" } | Stop-Process -Force -ErrorAction SilentlyContinue
    Start-Process -FilePath "cmd.exe" -ArgumentList "/c taskkill /F /IM edumind_server_old.exe /IM edumind_server.exe >nul 2>&1" -Wait -WindowStyle Hidden
    Start-Sleep -Milliseconds 500

    Write-Host "Starting fresh backend binary..."
    $backendCommand = 'set "PATH=C:\msys64\ucrt64\bin;C:\msys64\usr\bin;%PATH%" && set "EDUMIND_PORT=8080" && set "EDUMIND_DB=' +
        (Join-Path $projectRoot "database\edumind.db") +
        '" && cd /d "' + $projectRoot + '" && "' + $backendExe + '"'
    Start-Process -FilePath $env:ComSpec -ArgumentList @("/k", $backendCommand) `
        -WorkingDirectory $projectRoot | Out-Null
    Wait-ForService ${function:Test-BackendReady} "Backend"
    Write-Host "Backend is healthy on port 8080."

    if (Test-FrontendReady) {
        Write-Host "Frontend is already healthy on port 5173."
    } else {
        Write-Host "Starting frontend..."
        $frontendCommand = 'cd /d "' + $frontendRoot +
            '" && npm.cmd run dev -- --host 127.0.0.1 --port 5173 --strictPort'
        Start-Process -FilePath $env:ComSpec -ArgumentList @("/k", $frontendCommand) `
            -WorkingDirectory $frontendRoot | Out-Null
        Wait-ForService ${function:Test-FrontendReady} "Frontend"
        Write-Host "Frontend is healthy on port 5173."
    }

    Write-Host ""
    Write-Host "EduMind Nexus is running:"
    Write-Host "  Frontend: http://127.0.0.1:5173"
    Write-Host "  Backend:  http://127.0.0.1:8080"
    Start-Process "http://127.0.0.1:5173"
} catch {
    Write-Host "Startup failed: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}
