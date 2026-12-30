# Contributing to TinyFPS

TinyFPS is designed to stay ultra-lightweight, zero-bloat, and easy for both humans and AI assistants to work on.

## Rules & Style
- **C99**, 4-space indent, `snake_case` functions/vars, `PascalCase` types, `UPPER_CASE` macros.
- Keep every `.c` file `<= 300` lines; split cohesive modules (`x.h` + `x.c`) instead of growing files.
- `shared/` must NOT depend on `raylib.h` (or `enet.h`, except `netutil.h`).
- No per-frame `malloc` / `calloc` / `free`.
- No new external dependencies; textures are procedural, maps are ASCII `.txt`, SFX are tiny `.wav`.
- Update `GEMINI.md` (keep `<= 100` lines) whenever architecture, protocol, or layout changes.

## Adding a Map
1. Create an ASCII grid in `assets/maps/<name>.txt` (`#` wall, `=` crate, `P` pillar, `^` step platform, `S` spawn, `H` health, `A` ammo, `.` empty).
2. Register its name and fallback string in `shared/map.c`.

## Verification before PR
```bash
./build.ps1 && ./tools/smoke_test.ps1    # Windows
./build.sh  && ./tools/smoke_test.sh     # macOS / Linux
```
Confirm zero compiler warnings in `shared/`, `server/`, `client/`, `tools/`, and `SMOKE PASS`.
