$ErrorActionPreference = "Stop"

$projectRoot = Split-Path -Parent $PSScriptRoot
$compilerDirectory = "C:\msys64\ucrt64\bin"
$runtimeDirectory = "C:\msys64\usr\bin"
$sqliteCompiler = Join-Path $compilerDirectory "gcc.exe"
$cppCompiler = Join-Path $compilerDirectory "g++.exe"
$sqliteSource = Join-Path $PSScriptRoot "deps\sqlite3.c"
$sqliteObject = Join-Path $projectRoot "build\reset_sqlite3.o"
$resetSource = Join-Path $PSScriptRoot "reset-student-passwords.cpp"
$resetExecutable = Join-Path $projectRoot "build\reset_student_password.exe"

if (-not (Test-Path -LiteralPath $sqliteCompiler) -or
    -not (Test-Path -LiteralPath $cppCompiler)) {
    throw "MSYS2 UCRT64 compiler not found at $compilerDirectory"
}

$databasePath = if ($env:EDUMIND_DB) {
    if ([IO.Path]::IsPathRooted($env:EDUMIND_DB)) {
        $env:EDUMIND_DB
    } else {
        Join-Path $projectRoot $env:EDUMIND_DB
    }
} else {
    Join-Path $projectRoot "database\edumind.db"
}

if (-not (Test-Path -LiteralPath $databasePath -PathType Leaf)) {
    throw "Database file not found: $databasePath"
}

Write-Host "Database to update: $databasePath"
$confirmation = Read-Host "Type RESET to generate and set a unique random password for all 7 sample Students"
if ($confirmation -cne "RESET") {
    Write-Host "Cancelled; no database changes were made."
    exit 0
}

$env:PATH = "$compilerDirectory;$runtimeDirectory;$env:PATH"
New-Item -ItemType Directory -Force -Path (Join-Path $projectRoot "build") |
    Out-Null

& $sqliteCompiler -O2 -DSQLITE_THREADSAFE=1 -c $sqliteSource -o $sqliteObject
if ($LASTEXITCODE -ne 0) {
    throw "SQLite compilation failed"
}

& $cppCompiler -std=c++14 -O2 -Wall -Wextra `
    "-I$(Join-Path $PSScriptRoot 'deps')" `
    $resetSource $sqliteObject -largon2 -lbcrypt -o $resetExecutable
if ($LASTEXITCODE -ne 0) {
    throw "Password reset utility compilation failed"
}

& $resetExecutable $databasePath
if ($LASTEXITCODE -ne 0) {
    throw "Student password reset failed"
}

Write-Warning "Save the displayed credential list now. It cannot be recovered from the database later."
