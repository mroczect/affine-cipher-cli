#!/usr/bin/env sh
# Installation script for affine-cipher-cli
# Usage: curl -fsSL https://raw.githubusercontent.com/mroczect/affine-cipher-cli/master/scripts/install.sh | sh
set -eu

REPO="mroczect/affine-cipher-cli"
BIN_NAME="cipher_tool"

# Colors
if command -v tput >/dev/null 2>&1; then
    RED=$(tput setaf 1 2>/dev/null || true)
    GREEN=$(tput setaf 2 2>/dev/null || true)
    YELLOW=$(tput setaf 3 2>/dev/null || true)
    RESET=$(tput sgr0 2>/dev/null || true)
else
    RED='\033[0;31m'
    GREEN='\033[0;32m'
    YELLOW='\033[1;33m'
    RESET='\033[0m'
fi

info() { printf "${GREEN}==>${RESET} %s\n" "$1"; }
warn() { printf "${YELLOW}==>${RESET} %s\n" "$1"; }
error() { printf "${RED}ERROR:${RESET} %s\n" "$1" >&2; exit 1; }

# Detect OS
os="$(uname -s)"
case "$os" in
    Linux*) OS="linux" ;;
    Darwin*) OS="macos" ;;
    MINGW*|MSYS*|CYGWIN*) OS="windows" ;;
    *) error "Unsupported OS: $os" ;;
esac

# Detect architecture
arch="$(uname -m)"
case "$arch" in
    x86_64|amd64) ARCH="x86_64" ;;
    aarch64|arm64) ARCH="aarch64" ;;
    *) error "Unsupported architecture: $arch" ;;
esac

info "Detected: ${OS}-${ARCH}"

# Determine target and extension
if [ "$OS" = "windows" ]; then
    TARGET="x86_64-windows-gnu"
    EXT="zip"
    BIN_EXT=".exe"
else
    TARGET="${ARCH}-${OS}"
    EXT="tar.gz"
    BIN_EXT=""
fi

# Fetch latest version from GitHub API
info "Fetching latest release..."
if command -v curl >/dev/null 2>&1; then
    LATEST=$(curl -fsSL "https://api.github.com/repos/${REPO}/releases/latest")
    VERSION=$(echo "$LATEST" | grep '"tag_name"' | sed 's/.*"tag_name": "\([^"]*\)".*/\1/')
elif command -v wget >/dev/null 2>&1; then
    LATEST=$(wget -qO- "https://api.github.com/repos/${REPO}/releases/latest")
    VERSION=$(echo "$LATEST" | grep '"tag_name"' | sed 's/.*"tag_name": "\([^"]*\)".*/\1/')
else
    error "curl or wget required"
fi

[ -z "$VERSION" ] && error "Failed to fetch latest version"

info "Latest version: ${VERSION}"

# Construct download URL
ARCHIVE_NAME="${BIN_NAME}-${TARGET}-${VERSION}.${EXT}"
URL="https://github.com/${REPO}/releases/download/${VERSION}/${ARCHIVE_NAME}"

info "Downloading ${ARCHIVE_NAME}..."

# Create temp directory
TMPDIR=$(mktemp -d)
trap 'rm -rf "$TMPDIR"' EXIT

# Download
ARCHIVE="${TMPDIR}/${ARCHIVE_NAME}"
if command -v curl >/dev/null 2>&1; then
    curl -fsSL -o "$ARCHIVE" "$URL" || error "Download failed: $URL"
elif command -v wget >/dev/null 2>&1; then
    wget -q -O "$ARCHIVE" "$URL" || error "Download failed: $URL"
fi

# Extract
info "Extracting..."
cd "$TMPDIR"
if [ "$EXT" = "zip" ]; then
    command -v unzip >/dev/null 2>&1 || error "unzip required"
    unzip -q "$ARCHIVE"
else
    tar -xzf "$ARCHIVE"
fi

# Find binary
BINARY=$(find . -name "${BIN_NAME}${BIN_EXT}" -type f | head -1)
[ -z "$BINARY" ] && error "Binary not found in archive"

# Determine install location
if [ -n "${PREFIX:-}" ]; then
    BINDIR="${PREFIX}/bin"
elif [ "$OS" = "macos" ] && [ -d "/usr/local/bin" ]; then
    BINDIR="/usr/local/bin"
elif [ "$OS" = "linux" ] && [ -d "/usr/local/bin" ]; then
    BINDIR="/usr/local/bin"
elif [ -n "${HOME:-}" ] && [ -d "$HOME/.local/bin" ]; then
    BINDIR="$HOME/.local/bin"
else
    BINDIR="${HOME:-.}/.local/bin"
fi

mkdir -p "$BINDIR"

# Install
DEST="${BINDIR}/${BIN_NAME}${BIN_EXT}"
info "Installing to ${DEST}"

if [ -w "$BINDIR" ]; then
    cp "$BINARY" "$DEST"
    chmod +x "$DEST"
else
    warn "Requires sudo for ${BINDIR}"
    if command -v sudo >/dev/null 2>&1; then
        sudo cp "$BINARY" "$DEST"
        sudo chmod +x "$DEST"
    else
        error "Cannot write to ${BINDIR} and sudo not available"
    fi
fi

# Verify
info "Installation complete!"

if command -v "$BIN_NAME" >/dev/null 2>&1; then
    info "Verified: $(${BIN_NAME} --help 2>&1 | head -1 || echo 'installed successfully')"
else
    warn "Add ${BINDIR} to your PATH:"
    echo "  export PATH=\"${BINDIR}:\$PATH\""
fi
