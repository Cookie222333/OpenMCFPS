#!/usr/bin/env bash
# Quiet build. Usage: ./build.sh [Release|Debug] [--clean]
set -eu
cd "$(dirname "$0")"

CONFIG=Release
CLEAN=0
CONFIG_SET=0
for arg in "$@"; do
    case "$arg" in
        Release|Debug)
            if [ "$CONFIG_SET" -eq 1 ]; then
                echo "Usage: $0 [Release|Debug] [--clean]" >&2
                exit 2
            fi
            CONFIG="$arg"
            CONFIG_SET=1
            ;;
        --clean) CLEAN=1 ;;
        *) echo "Usage: $0 [Release|Debug] [--clean]" >&2; exit 2 ;;
    esac
done

if ! command -v cmake >/dev/null 2>&1; then
    echo "cmake not found" >&2
    exit 1
fi

if [ "$CLEAN" -eq 1 ]; then
    rm -rf build
fi
mkdir -p build

problems() {
    awk '
        /(^|[[:space:]])(fatal )?error:|CMake Error|: error [A-Z][0-9]+/ ||
        (/: warning:/ && /[\/]?(client|server|shared|editor|tools)[\/]/) {
            if (!seen[$0]++ && count++ < 40) print
        }
    ' "$1"
}

failed() {
    problems "$1"
    echo "$2 FAILED ($1)" >&2
    tail -n 20 "$1" >&2
    exit 1
}

# Reconfigure to apply the requested build type even when a cache exists.
if ! cmake -S . -B build -DCMAKE_BUILD_TYPE="$CONFIG" > build/configure.log 2>&1; then
    failed build/configure.log CONFIGURE
fi

if ! cmake --build build --config "$CONFIG" --parallel > build/build.log 2>&1; then
    failed build/build.log BUILD
fi
problems build/build.log
for f in build/bin/tinyfps*; do
    if [ -f "$f" ]; then
        printf "%-22s %6d KB\n" "$(basename "$f")" "$(( $(wc -c < "$f") / 1024 ))"
    fi
done
echo "BUILD OK"
