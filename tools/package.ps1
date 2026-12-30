# Package official OpenMCFPS Windows release zip & optional cross-platform source bundle into build/dist/ (<= 10 MB).
param([string]$Version = "9.1.0", [switch]$WithSource)
$ErrorActionPreference = "Stop"
$root  = Split-Path -Parent $PSScriptRoot
$bin   = Join-Path $root "build\bin"
$dist  = Join-Path $root "build\dist"
$stage = Join-Path $dist "openmcfps-windows-$Version"
$zip   = Join-Path $dist "openmcfps-windows-$Version.zip"

if (-not (Test-Path (Join-Path $bin "tinyfps.exe"))) { Write-Host "Run ./build.ps1 first"; exit 1 }
if (Test-Path $stage) { Remove-Item -Recurse -Force $stage }
if (Test-Path $zip) { Remove-Item -Force $zip }
New-Item -ItemType Directory -Force $stage | Out-Null

Copy-Item (Join-Path $bin "tinyfps.exe") $stage
Copy-Item (Join-Path $bin "tinyfps_server.exe") $stage
if (Test-Path (Join-Path $bin "tinyfps_editor.exe")) { Copy-Item (Join-Path $bin "tinyfps_editor.exe") $stage }
Copy-Item -Recurse (Join-Path $root "assets") (Join-Path $stage "assets")
Copy-Item (Join-Path $root "README.md") $stage
Copy-Item (Join-Path $root "SERVER_GUIDE.md") $stage
Copy-Item (Join-Path $root "LICENSE") $stage
Copy-Item (Join-Path $root "NOTICE") $stage
$plgDir = Join-Path $stage "plugins"
New-Item -ItemType Directory -Force $plgDir | Out-Null
Copy-Item (Join-Path $root "server\plugin_api.h") $plgDir
Copy-Item (Join-Path $root "plugins\example_plugin.c") $plgDir

Compress-Archive -Path $stage -DestinationPath $zip -CompressionLevel Optimal
$sz = (Get-Item $zip).Length
Write-Host ("PACKAGE OK: {0} ({1:N0} KB)" -f (Split-Path -Leaf $zip), ($sz / 1KB))
if ($sz -gt 10MB) { Write-Host "PACKAGE TOO LARGE (> 10 MB)"; exit 1 }

if ($WithSource) {
    $srcStage = Join-Path $dist "openmcfps-macos-linux-source-$Version"
    $srcZip   = Join-Path $dist "openmcfps-macos-linux-source-$Version.zip"
    if (Test-Path $srcStage) { Remove-Item -Recurse -Force $srcStage }
    if (Test-Path $srcZip) { Remove-Item -Force $srcZip }
    New-Item -ItemType Directory -Force $srcStage | Out-Null
    foreach ($d in @("shared","server","client","editor","plugins","tools","assets",".github")) {
        $sp = Join-Path $root $d
        if (Test-Path $sp) { Copy-Item -Recurse $sp (Join-Path $srcStage $d) }
    }
    foreach ($f in @("CMakeLists.txt","build.sh","build.ps1","README.md","SERVER_GUIDE.md","LICENSE","NOTICE")) {
        $fp = Join-Path $root $f
        if (Test-Path $fp) { Copy-Item $fp $srcStage }
    }
    Compress-Archive -Path $srcStage -DestinationPath $srcZip -CompressionLevel Optimal
    $ssz = (Get-Item $srcZip).Length
    Write-Host ("SOURCE PACKAGE OK: {0} ({1:N0} KB)" -f (Split-Path -Leaf $srcZip), ($ssz / 1KB))
}
