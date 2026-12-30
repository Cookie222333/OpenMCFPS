#!/usr/bin/env bash
# Quiet build: prints only errors (+ warnings from our own code) and "BUILD OK".
# Usage: ./build.sh [Release|Debug] [--clean]
set -u
cd "$(dirname "$0")"
CONFIG="${1:-Release}"
[ "${2:-}" = "--clean" ] && rm -rf build
mkdir -p build

problems() {
    grep -E 'error|CMake Error|warning' "$1" | grep -E 'error|CMake Error|/(client|server|shared|editor|tools)/' | awk '!seen[$0]++' | head -40
}

if [ ! -f build/CMakeCache.txt ]; then
    if ! cmake -S . -B build -DCMAKE_BUILD_TYPE="$CONFIG" > build/configure.log 2>&1; then
        problems build/configure.log; echo "CONFIGURE FAILED (build/configure.log)"; exit 1
    fi
fi

if ! cmake --build build --config "$CONFIG" --parallel > build/build.log 2>&1; then
    problems build/build.log; echo "BUILD FAILED (build/build.log)"; exit 1
fi
problems build/build.log
for f in build/bin/tinyfps*; do
    [ -f "$f" ] && printf "%-22s %6d KB\n" "$(basename "$f")" $(( $(wc -c < "$f") / 1024 ))
done
echo "BUILD OK"
