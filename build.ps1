# Quiet build: prints only errors (+ warnings from our own code) and "BUILD OK".
# Usage: ./build.ps1 [-Config Release|Debug] [-Clean]
param([string]$Config = "Release", [switch]$Clean)
$ErrorActionPreference = "Continue"
$root  = $PSScriptRoot
$build = Join-Path $root "build"

$cmake = (Get-Command cmake -ErrorAction SilentlyContinue).Source
if (-not $cmake -and (Test-Path "$env:ProgramFiles\CMake\bin\cmake.exe")) { $cmake = "$env:ProgramFiles\CMake\bin\cmake.exe" }
if (-not $cmake) { $cmake = (Get-ChildItem "$env:APPDATA\Python\Python*\Scripts\cmake.exe" -ErrorAction SilentlyContinue | Select-Object -First 1).FullName }
if (-not $cmake) { Write-Host "cmake not found. Install it: pip install --user cmake"; exit 1 }

if ($Clean -and (Test-Path $build)) { Remove-Item -Recurse -Force $build }
New-Item -ItemType Directory -Force $build | Out-Null

function Show-Problems($log) {
    Get-Content $log | ForEach-Object {
        if ($_ -match '^-- Testing if ') { return }
        if ($_ -match ':\s*error|CMake Error' -or ($_ -match ':\s*warning' -and $_ -match '[\\/](client|server|shared|tools)[\\/]')) { $_.Trim() }
    } | Select-Object -Unique -First 40
}

if (-not (Test-Path (Join-Path $build "CMakeCache.txt"))) {
    & $cmake -S $root -B $build *> (Join-Path $build "configure.log")
    if ($LASTEXITCODE -ne 0) { Show-Problems (Join-Path $build "configure.log"); Write-Host "CONFIGURE FAILED (build/configure.log)"; exit 1 }
}

$log = Join-Path $build "build.log"
& $cmake --build $build --config $Config --parallel *> $log
$code = $LASTEXITCODE
Show-Problems $log
if ($code -ne 0) { Write-Host "BUILD FAILED (build/build.log)"; exit 1 }

Get-ChildItem (Join-Path $build "bin") -Filter *.exe | ForEach-Object { "{0,-22} {1,6:N0} KB" -f $_.Name, ($_.Length / 1KB) }
Write-Host "BUILD OK"
