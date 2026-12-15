#!/usr/bin/env bash
set -euo pipefail

VERSION="${1:-dev}"
DIST="dist"
ZIG="${ZIG:-zig}"

command -v "$ZIG" >/dev/null || { echo "zig not found"; exit 1; }

rm -rf "$DIST" build-zig
mkdir -p "$DIST" build-zig

SRC="src/mod.cpp src/affine.cpp src/cli.cpp src/main.cpp"
CFLAGS="-std=c++20 -Wall -Wextra -Wpedantic -O2"

build() {
    local target="$1" bin="$2" ext="${3:-tar.gz}"
    local out="build-zig/${target//\//-}/${bin}"
    mkdir -p "$(dirname "$out")"

    if $ZIG c++ $CFLAGS -target "$target" -fno-sanitize=undefined -o "$out" $SRC 2>&1; then
        local dir="${DIST}/cipher_tool-${target}-${VERSION}"
        mkdir -p "$dir"
        cp "$out" "$dir/"
        for f in README.md LICENSE CHANGELOG.md; do
            [ -f "$f" ] && cp "$f" "$dir/"
        done

        if [ "$ext" = "zip" ]; then
            (cd "$DIST" && zip -rq "cipher_tool-${target}-${VERSION}.zip" "cipher_tool-${target}-${VERSION}")
        else
            tar -czf "${DIST}/cipher_tool-${target}-${VERSION}.${ext}" -C "$DIST" "cipher_tool-${target}-${VERSION}"
        fi
        echo "ok: $target"
    else
        echo "fail: $target"
    fi
}

build x86_64-linux-gnu    cipher_tool     tar.gz
build x86_64-linux-musl   cipher_tool     tar.gz
build aarch64-linux-gnu   cipher_tool     tar.gz
build aarch64-linux-musl  cipher_tool     tar.gz
build x86_64-macos        cipher_tool     tar.gz
build aarch64-macos       cipher_tool     tar.gz
build x86_64-windows-gnu  cipher_tool.exe zip

(cd "$DIST" && sha256sum *.tar.gz *.zip 2>/dev/null > SHA256SUMS.txt || true)
ls -lh "$DIST"/
