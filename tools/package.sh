#!/usr/bin/env bash
# Package official OpenMCFPS macOS (.app + zip) or Linux (.tar.gz) release into build/dist/ (<= 10 MB).
set -euo pipefail
VER="${1:-9.1.0}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BIN="$ROOT/build/bin"
DIST="$ROOT/build/dist"
OS="$(uname)"
mkdir -p "$DIST"

make_mac_app() {
    local app_dir="$1" bin_name="$2" disp_name="$3" bundle_id="$4"
    mkdir -p "$app_dir/Contents/MacOS" "$app_dir/Contents/Resources"
    cp "$BIN/$bin_name" "$app_dir/Contents/MacOS/$bin_name"
    chmod +x "$app_dir/Contents/MacOS/$bin_name"
    cp -R "$ROOT/assets" "$app_dir/Contents/MacOS/assets"
    cat > "$app_dir/Contents/Info.plist" <<EOF
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
  <key>CFBundleName</key><string>$disp_name</string>
  <key>CFBundleIdentifier</key><string>$bundle_id</string>
  <key>CFBundleVersion</key><string>$VER</string>
  <key>CFBundleExecutable</key><string>$bin_name</string>
  <key>CFBundlePackageType</key><string>APPL</string>
  <key>NSHighResolutionCapable</key><true/>
</dict></plist>
EOF
}

if [ "$OS" = "Darwin" ]; then
    STAGE="$DIST/openmcfps-macos-$VER"
    rm -rf "$STAGE" "$DIST/openmcfps-macos-$VER.zip"
    mkdir -p "$STAGE"
    make_mac_app "$STAGE/OpenMCFPS.app" "tinyfps" "OpenMCFPS" "org.openmcfps.client"
    if [ -f "$BIN/tinyfps_editor" ]; then
        make_mac_app "$STAGE/OpenMCFPS_Editor.app" "tinyfps_editor" "OpenMCFPS Map Editor" "org.openmcfps.editor"
    fi
    cp "$BIN/tinyfps_server" "$STAGE/"
    chmod +x "$STAGE/tinyfps_server"
    cp "$ROOT/README.md" "$ROOT/SERVER_GUIDE.md" "$ROOT/LICENSE" "$ROOT/NOTICE" "$STAGE/"
    mkdir -p "$STAGE/plugins"
    cp "$ROOT/server/plugin_api.h" "$ROOT/plugins/example_plugin.c" "$STAGE/plugins/"
    (cd "$DIST" && zip -qry "openmcfps-macos-$VER.zip" "openmcfps-macos-$VER")
    OUT="$DIST/openmcfps-macos-$VER.zip"
else
    STAGE="$DIST/openmcfps-linux-$VER"
    rm -rf "$STAGE" "$DIST/openmcfps-linux-$VER.tar.gz"
    mkdir -p "$STAGE"
    cp "$BIN/tinyfps" "$BIN/tinyfps_server" "$STAGE/"
    if [ -f "$BIN/tinyfps_editor" ]; then cp "$BIN/tinyfps_editor" "$STAGE/"; fi
    chmod +x "$STAGE/tinyfps" "$STAGE/tinyfps_server"
    [ -f "$STAGE/tinyfps_editor" ] && chmod +x "$STAGE/tinyfps_editor"
    cp -R "$ROOT/assets" "$STAGE/assets"
    cat > "$STAGE/play.sh" <<'EOF'
#!/usr/bin/env bash
cd "$(dirname "$0")" && exec ./tinyfps "$@"
EOF
    cat > "$STAGE/map_editor.sh" <<'EOF'
#!/usr/bin/env bash
cd "$(dirname "$0")" && exec ./tinyfps_editor "$@"
EOF
    chmod +x "$STAGE/play.sh" "$STAGE/map_editor.sh"
    cp "$ROOT/README.md" "$ROOT/SERVER_GUIDE.md" "$ROOT/LICENSE" "$ROOT/NOTICE" "$STAGE/"
    mkdir -p "$STAGE/plugins"
    cp "$ROOT/server/plugin_api.h" "$ROOT/plugins/example_plugin.c" "$STAGE/plugins/"
    tar -C "$DIST" -czf "$DIST/openmcfps-linux-$VER.tar.gz" "openmcfps-linux-$VER"
    OUT="$DIST/openmcfps-linux-$VER.tar.gz"
fi

SZ=$(wc -c < "$OUT")
echo "PACKAGE OK: $(basename "$OUT") ($((SZ / 1024)) KB)"
[ "$SZ" -le 10485760 ] || { echo "PACKAGE TOO LARGE (> 10 MB)"; exit 1; }
