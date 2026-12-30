#!/usr/bin/env bash
# OpenMCFPS v9.0 cross-platform smoke test: BFS + MC-Balance + 10p Dust2 Defuse + Aim_Botz + sizes.
set -u
BIN="$(cd "$(dirname "$0")/../build/bin" && pwd)"
PORT=27999
SLOG="$BIN/../server.log"

"$BIN/tinyfps_bot" --verify || { echo "SMOKE FAIL (verify)"; exit 1; }

"$BIN/tinyfps_server" --port $PORT --ticks 420 --bind 127.0.0.1 --map 0 --mode defuse --bots 8 --limit 13 > "$SLOG" 2>&1 &
SRV=$!
sleep 0.35
"$BIN/tinyfps_bot" --port $PORT --name Notch --timeout 10000 --combat --loss 5 --pri 26 --sec 9 &
B2=$!
"$BIN/tinyfps_bot" --port $PORT --name Alex --timeout 10000 --combat --pri 32 --sec 2
RC1=$?
wait $B2; RC2=$?
wait $SRV; S=$?

"$BIN/tinyfps_server" --port 27981 --ticks 90 --bind 127.0.0.1 --map 1 --mode ffa --bots 4 > "$BIN/../map1.log" 2>&1 &
MS=$!
sleep 0.3
"$BIN/tinyfps_bot" --port 27981 --timeout 2500 --combat --pri 26 --sec 1
MB=$?
wait $MS; MS_RC=$?

CLI_SZ=$(wc -c < "$BIN/tinyfps")
SRV_SZ=$(wc -c < "$BIN/tinyfps_server")
if [ $RC1 -eq 0 ] && [ $RC2 -eq 0 ] && [ $S -eq 0 ] && [ $MB -eq 0 ] && [ $MS_RC -eq 0 ] && [ "$CLI_SZ" -le 3670016 ] && [ "$SRV_SZ" -le 1048576 ]; then
    echo "SMOKE PASS (10p Dust2 Defuse + Aim_Botz, client=$((CLI_SZ/1024)) KB, server=$((SRV_SZ/1024)) KB)"
    exit 0
fi
cat "$SLOG"
echo "SMOKE FAIL (bot1=$RC1 bot2=$RC2 server=$S aimbotz=$MB/$MS_RC cli=$CLI_SZ srv=$SRV_SZ)"
exit 1
