#!/bin/bash
#
# Ubuntu 22.04/24.04 one-command build script for V3 Blade Nii 2.6.2 (TempoTec V3 Blaze).
#
# Usage:
#   ./build-ubuntu.sh --install-deps
#   ./build-ubuntu.sh --emulator
#   ./build-ubuntu.sh --web-emulator
#   ./build-ubuntu.sh --web-static
#   ./build-ubuntu.sh --stock /path/to/v3_analog_2025.upt.stock
#   ./build-ubuntu.sh --plugins
#   SONIX_DISABLE_MULTITOUCH=1 ./build-ubuntu.sh --stock /path/to/v3_analog_2025.upt.stock
#

set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" >/dev/null 2>&1 && pwd)"
PLAYER_DIR="$ROOT_DIR/sonix-player"
PACKER_DIR="$ROOT_DIR/sonix-packer"
DIST_DIR="$ROOT_DIR/dist"

MODE=""
STOCK_UPT=""

while [ $# -gt 0 ]; do
    case "$1" in
        --install-deps) MODE="deps"; shift ;;
        --emulator)     MODE="emu"; shift ;;
        --web-emulator) MODE="web"; shift ;;
        --web-static)   MODE="static"; shift ;;
        --plugins)      MODE="plugins"; shift ;;
        --stock)        MODE="fw"; STOCK_UPT="${2:-}"; shift 2 ;;
        -h|--help)
            sed -n '2,13p' "$0"
            exit 0
            ;;
        *) echo "Unknown arg: $1" >&2; exit 1 ;;
    esac
done

[ -n "$MODE" ] || { echo "Use --install-deps, --emulator, --web-emulator, --web-static, --plugins, or --stock <path>" >&2; exit 1; }

if [ "$MODE" = "deps" ]; then
    sudo apt-get update
    sudo apt-get install -y --no-install-recommends \
        build-essential git pkg-config wget curl ca-certificates \
        texinfo bison flex gawk gperf patch xz-utils bzip2 gzip \
        autoconf automake libtool libtool-bin \
        libgmp-dev libmpfr-dev libmpc-dev \
        p7zip-full squashfs-tools genisoimage xorriso python3 nodejs \
        libsdl2-dev libfreetype-dev libopusfile-dev libwavpack-dev
    echo "All Ubuntu build dependencies installed."
    exit 0
fi

if [ "$MODE" = "emu" ]; then
    echo "==> Building native 320x480 SDL2 host emulator..."
    make -C "$PLAYER_DIR" -j"$(nproc)"
    echo "==> Done! Run: $PLAYER_DIR/sonix_player_host"
    exit 0
fi

if [ "$MODE" = "web" ]; then
    echo "==> Building headless 320x480 web emulator (no X11/display required)..."
    make -C "$PLAYER_DIR" web-emu -j"$(nproc)"
    WEB_HOST="${HOST:-0.0.0.0}"
    WEB_PORT="${PORT:-9090}"
    echo "==> Starting web emulator on http://${WEB_HOST}:${WEB_PORT}"
    echo "    Tip (SSH tunnel from your PC): ssh -L ${WEB_PORT}:127.0.0.1:${WEB_PORT} <user>@<server-ip>"
    echo "    Then open http://localhost:${WEB_PORT} in Chrome."
    exec env HOST="$WEB_HOST" PORT="$WEB_PORT" node "$ROOT_DIR/tools/v1-emulator/server.mjs"
fi

if [ "$MODE" = "static" ]; then
    echo "==> Building static WebAssembly emulator for GitHub Pages..."
    make -C "$PLAYER_DIR" web-wasm -j"$(nproc)"
    node "$ROOT_DIR/tools/v1-emulator/pack-wasm-bundle.mjs" --stage-pages "$DIST_DIR/pages"
    echo "==> Static site ready in $DIST_DIR/pages/"
    echo "    (Deploy that folder to GitHub Pages or push to main to trigger the workflow.)"
    exit 0
fi

if [ "$MODE" = "plugins" ]; then
    CROSS_CC="$PLAYER_DIR/rockbox-toolchain/bin/mipsel-rockbox-linux-gnu-gcc"
    if [ ! -x "$CROSS_CC" ]; then
        echo "ERROR: MIPS cross-compiler not found at $CROSS_CC" >&2
        echo "Run './build-ubuntu.sh --stock <path>' (or 'make -C sonix-player rockbox-toolchain') first." >&2
        exit 1
    fi
    if [ ! -d "$ROOT_DIR/sdk/sonix-plugin-sdk" ]; then
        echo "ERROR: sdk/sonix-plugin-sdk not found." >&2
        exit 1
    fi

    echo "==> Building external microSD plugins (V3_Blade_Nii_Plugins_Pack.zip)..."
    mkdir -p "$DIST_DIR"
    make -C "$ROOT_DIR/sdk/sonix-plugin-sdk" target
    rm -f "$DIST_DIR/V3_Blade_Nii_Plugins_Pack.zip"
    if command -v zip >/dev/null 2>&1; then
        (cd "$ROOT_DIR/sdk/sonix-plugin-sdk/dist" && zip -rq "$DIST_DIR/V3_Blade_Nii_Plugins_Pack.zip" Plugins)
    else
        python3 - "$ROOT_DIR/sdk/sonix-plugin-sdk/dist" "$DIST_DIR/V3_Blade_Nii_Plugins_Pack.zip" <<'PY'
import os, sys, zipfile
src, out = sys.argv[1], sys.argv[2]
with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED) as zf:
    for root, _, files in os.walk(os.path.join(src, "Plugins")):
        for fn in files:
            fp = os.path.join(root, fn)
            zf.write(fp, os.path.relpath(fp, src))
PY
    fi
    echo "==> Packaged:"
    ls -lh "$DIST_DIR/V3_Blade_Nii_Plugins_Pack.zip"
    exit 0
fi

if [ "$MODE" = "fw" ]; then
    [ -n "$STOCK_UPT" ] && [ -f "$STOCK_UPT" ] || { echo "ERROR: --stock <v3_analog_2025.upt.stock> required." >&2; exit 1; }
    chmod +x "$PACKER_DIR"/*.sh
    chmod +x "$PLAYER_DIR"/rockboxdev/*.sh "$ROOT_DIR"/tools/*.sh 2>/dev/null || true

    echo "==> Cross-compiling Sonix Player for Ingenic X1600 (MIPS32r2 / glibc 2.22)..."
    make -C "$PLAYER_DIR" target -j"$(nproc)"

    install -m 0755 "$PLAYER_DIR/sonix_player" "$PACKER_DIR/sonix_player"
    install -m 0755 "$PLAYER_DIR/sonix_launch" "$PACKER_DIR/sonix_launch"

    echo "==> Packing v3_analog_2025.upt..."
    "$PACKER_DIR/sonix_v3_blaze_packer.sh" "$STOCK_UPT"

    mkdir -p "$DIST_DIR"
    cp -f "$PACKER_DIR/v3_analog_2025.upt" "$DIST_DIR/v3_analog_2025.upt"
    cp -f "$PACKER_DIR/v3_analog_2025_md5.txt" "$DIST_DIR/v3_analog_2025_md5.txt"
    cp -f "$PLAYER_DIR/sonix_player_debug" "$DIST_DIR/sonix_player_debug" 2>/dev/null || true

    echo ""
    echo "==> Output ready in $DIST_DIR/"
    ls -lh "$DIST_DIR/"
fi
