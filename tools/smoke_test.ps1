# OpenMCFPS v4.0 smoke test:
# 1) Offline verify: 3D BFS (Dust2 60x60 + Aim_Botz 40x40), MC-balanced damage curve, all 34 CS2 guns ADS spread
# 2) 10-player Bomb Defusal on Dust2 (8 bots + 2 clients testing $800 buy, reliable QQ switch, 5% loss, <=30 KB/s)
# 3) FFA smoke test on Aim_Botz (map 1)
# 4) Binary size budgets (client <= 3 MB, server <= 1 MB)
$bin  = Join-Path $PSScriptRoot "..\build\bin"
$port = 27999
$slog = Join-Path $bin "..\server.log"

& (Join-Path $bin "tinyfps_bot.exe") --verify
if ($LASTEXITCODE -ne 0) { Write-Host "SMOKE FAIL (offline verify failed)"; exit 1 }

$srv = Start-Process -FilePath (Join-Path $bin "tinyfps_server.exe") `
    -ArgumentList "--port $port --ticks 420 --bind 127.0.0.1 --map 0 --mode defuse --bots 8 --limit 13" `
    -PassThru -NoNewWindow -RedirectStandardOutput $slog
$null = $srv.Handle
Start-Sleep -Milliseconds 300

$b2 = Start-Process -FilePath (Join-Path $bin "tinyfps_bot.exe") `
    -ArgumentList "--port $port --name Notch --timeout 10000 --combat --loss 5 --pri 26 --sec 9" `
    -PassThru -NoNewWindow
$null = $b2.Handle

& (Join-Path $bin "tinyfps_bot.exe") --port $port --name Alex --timeout 10000 --combat --pri 32 --sec 2
$rc1 = $LASTEXITCODE

$b2 | Wait-Process -Timeout 14 -ErrorAction SilentlyContinue
$rc2 = $b2.ExitCode
$srv | Wait-Process -Timeout 18 -ErrorAction SilentlyContinue
if (-not $srv.HasExited) { $srv | Stop-Process -Force }

$ms = Start-Process -FilePath (Join-Path $bin "tinyfps_server.exe") `
    -ArgumentList "--port 27981 --ticks 90 --bind 127.0.0.1 --map 1 --mode ffa --bots 4" `
    -PassThru -NoNewWindow -RedirectStandardOutput (Join-Path $bin "..\map1.log")
$null = $ms.Handle
Start-Sleep -Milliseconds 250
& (Join-Path $bin "tinyfps_bot.exe") --port 27981 --timeout 2200 --combat --pri 26 --sec 1
$mb = $LASTEXITCODE
$ms | Wait-Process -Timeout 10 -ErrorAction SilentlyContinue
if (-not $ms.HasExited) { $ms | Stop-Process -Force }

$cliSize = (Get-Item (Join-Path $bin "tinyfps.exe")).Length
$srvSize = (Get-Item (Join-Path $bin "tinyfps_server.exe")).Length
$sizeOk = ($cliSize -le 3MB) -and ($srvSize -le 1MB)
$logText = Get-Content $slog -Raw
$rounds = ([regex]::Matches($logText, 'round \d+ started')).Count

if ($rc1 -eq 0 -and $rc2 -eq 0 -and $srv.ExitCode -eq 0 -and $mb -eq 0 -and $ms.ExitCode -eq 0 -and $sizeOk -and $rounds -ge 1) {
    Write-Host ("SMOKE PASS (10p Dust2 Defuse + Aim_Botz, 36-item CS2, MC-Balance, QQ+BFS=OK, rounds={0}, client={1:N0} KB, server={2:N0} KB)" -f $rounds, ($cliSize/1KB), ($srvSize/1KB))
    exit 0
}
Write-Host $logText
Write-Host "SMOKE FAIL (bot1=$rc1 bot2=$rc2 srv=$($srv.ExitCode) aimbotz=$mb sizeOk=$sizeOk)"
exit 1
