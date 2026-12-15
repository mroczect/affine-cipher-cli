#!/usr/bin/env sh
set -eu

REPO="mroczect/affine-cipher-cli"
BIN_NAME="cipher_tool"
VERSION_OVERRIDE="${1:-}"

RED='\033[0;31m'; GREEN='\033[0;32m'; YELLOW='\033[1;33m'; NC='\033[0m'
info()  { printf "${GREEN}==>${NC} %s\n" "$1"; }
warn()  { printf "${YELLOW}==>${NC} %s\n" "$1"; }
error() { printf "${RED}ERROR:${NC} %s\n" "$1" >&2; exit 1; }

# ============================================================================
# Detect OS & arch
# ============================================================================
os="$(uname -s)"
case "$os" in
    Linux*)  OS="linux" ;;
    Darwin*) OS="macos" ;;
    MINGW*|MSYS*|CYGWIN*) OS="windows" ;;
    *) error "Unsupported OS: $os" ;;
esac

arch="$(uname -m)"
case "$arch" in
    x86_64|amd64) ARCH="x86_64" ;;
    aarch64|arm64) ARCH="aarch64" ;;
    *) error "Unsupported architecture: $arch" ;;
esac

info "Detected: ${OS}-${ARCH}"

# ============================================================================
# Determine target, archive extension, binary name
# ============================================================================
if [ "$OS" = "windows" ]; then
    TARGET="x86_64-windows-gnu"
    EXT="zip"
    BIN_EXT=".exe"
elif [ "$OS" = "linux" ]; then
    # Prefer musl (static) to avoid glibc version mismatches
    TARGET="${ARCH}-linux-musl"
    EXT="tar.gz"
    BIN_EXT=""
else
    TARGET="${ARCH}-macos"
    EXT="tar.gz"
    BIN_EXT=""
fi

# ============================================================================
# Resolve version (no GitHub API call — avoids 403 rate limit)
# ============================================================================
if [ -n "$VERSION_OVERRIDE" ]; then
    VERSION="$VERSION_OVERRIDE"
    info "Using override version: ${VERSION}"
else
    info "Resolving latest version via release redirect..."

    # GitHub's /releases/latest returns 302 redirect to /releases/tag/vX.Y.Z
    # We follow the redirect with -L and capture the final URL, then parse tag.
    RELEASE_URL="https://github.com/${REPO}/releases/latest"

    if command -v curl >/dev/null 2>&1; then
        FINAL_URL=$(curl -fsSL -o /dev/null -w '%{url_effective}' "$RELEASE_URL") \
            || error "Failed to resolve latest version. Network issue or no releases exist."
    elif command -v wget >/dev/null 2>&1; then
        FINAL_URL=$(wget --server-response --max-redirect=5 -O /dev/null "$RELEASE_URL" 2>&1 \
            | grep -i "^Location:" | tail -1 | awk '{print $2}')
        [ -z "$FINAL_URL" ] && error "Failed to resolve latest version via wget."
    else
        error "curl or wget required"
    fi

    # Extract tag from URL like: .../releases/tag/v1.0.8
    VERSION=$(echo "$FINAL_URL" | sed 's|.*/tag/||' | sed 's|[?#].*||')
    [ -z "$VERSION" ] && error "Could not parse version from: $FINAL_URL"

    info "Latest version: ${VERSION}"
fi

# ============================================================================
# Download archive directly (no API)
# ============================================================================
ARCHIVE_NAME="${BIN_NAME}-${TARGET}-${VERSION}.${EXT}"
DOWNLOAD_URL="https://github.com/${REPO}/releases/download/${VERSION}/${ARCHIVE_NAME}"

info "Downloading ${ARCHIVE_NAME}..."

TMPDIR=$(mktemp -d)
trap 'rm -rf "$TMPDIR"' EXIT
ARCHIVE="${TMPDIR}/${ARCHIVE_NAME}"

if command -v curl >/dev/null 2>&1; then
    curl -fsSL --retry 3 -o "$ARCHIVE" "$DOWNLOAD_URL" \
        || error "Download failed: $DOWNLOAD_URL"
elif command -v wget >/dev/null 2>&1; then
    wget -q --tries=3 -O "$ARCHIVE" "$DOWNLOAD_URL" \
        || error "Download failed: $DOWNLOAD_URL"
fi

info "Downloaded $(du -h "$ARCHIVE" | cut -f1)"

# ============================================================================
# Extract
# ============================================================================
info "Extracting..."
cd "$TMPDIR"
if [ "$EXT" = "zip" ]; then
    command -v unzip >/dev/null 2>&1 || error "unzip required"
    unzip -q "$ARCHIVE"
else
    tar -xzf "$ARCHIVE"
fi

# ============================================================================
# Find binary (handle both flat and nested archive structures)
# ============================================================================
BINARY=$(find . -name "${BIN_NAME}${BIN_EXT}" -type f | head -1)
[ -z "$BINARY" ] && error "Binary not found in archive"

# ============================================================================
# Install location
# ============================================================================
if [ -n "${PREFIX:-}" ]; then
    BINDIR="${PREFIX}/bin"
elif [ -d "/usr/local/bin" ] && [ -w "/usr/local/bin" ]; then
    BINDIR="/usr/local/bin"
elif [ -d "$HOME/.local/bin" ]; then
    BINDIR="$HOME/.local/bin"
else
    BINDIR="$HOME/.local/bin"
fi

mkdir -p "$BINDIR"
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

# ============================================================================
# Verify + PATH hint
# ============================================================================
info "Installation complete!"

if [ "$OS" != "windows" ]; then
    # Check if BINDIR is in PATH
    case ":$PATH:" in
        *":${BINDIR}:"*) ;;
        *)
            warn "Add to PATH:"
            echo "  export PATH=\"${BINDIR}:\$PATH\""
            ;;
    esac
fi

# Quick smoke test
if "$DEST" --help >/dev/null 2>&1; then
    info "Verified: binary runs successfully"
else
    warn "Binary installed but could not run --help"
fi

info "Run '${BIN_NAME} --help' to get started"
