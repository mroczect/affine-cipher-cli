name: CD - Cross-Platform Release (Zig)

on:
  push:
    tags:
      - 'v*'

permissions:
  contents: write

jobs:
  build:
    name: Cross-compile all targets with Zig
    runs-on: ubuntu-latest
    timeout-minutes: 30
    steps:
      - name: Checkout code
        uses: actions/checkout@v4
        with:
          fetch-depth: 0

      - name: Install Zig
        run: |
          ZIG_VERSION="0.13.0"
          wget -q "https://ziglang.org/download/${ZIG_VERSION}/zig-linux-x86_64-${ZIG_VERSION}.tar.xz"
          tar -xf "zig-linux-x86_64-${ZIG_VERSION}.tar.xz"
          echo "$(pwd)/zig-linux-x86_64-${ZIG_VERSION}" >> "$GITHUB_PATH"
          zig version

      - name: Install zip (for Windows archive)
        run: sudo apt-get update && sudo apt-get install -y zip

      - name: Build all release targets
        run: ./scripts/build-release.sh "${GITHUB_REF_NAME}"

      - name: Verify all artifacts
        run: |
          echo "=== Artifacts built ==="
          ls -lh dist/
          echo ""
          echo "=== Checksums ==="
          cat dist/SHA256SUMS.txt

      - name: Upload all artifacts
        uses: actions/upload-artifact@v4
        with:
          name: release-assets
          path: dist/*
          retention-days: 7
          if-no-files-found: error

  release:
    name: Create GitHub Release
    needs: build
    runs-on: ubuntu-latest
    steps:
      - name: Checkout code
        uses: actions/checkout@v4
        with:
          fetch-depth: 0

      - name: Download build artifacts
        uses: actions/download-artifact@v4
        with:
          name: release-assets
          path: ./release-assets

      - name: List release assets
        run: ls -lh ./release-assets/

      - name: Find previous tag for changelog link
        id: prev_tag
        run: |
          PREV_TAG=$(git describe --tags --abbrev=0 HEAD^ 2>/dev/null || echo "")
          echo "prev_tag=${PREV_TAG}" >> "$GITHUB_OUTPUT"
          echo "Previous tag: ${PREV_TAG:-'(none - first release)'}"

      - name: Generate release notes
        run: |
          VERSION="${GITHUB_REF_NAME}"
          PREV="${{ steps.prev_tag.outputs.prev_tag }}"

          cat > release_notes.md << 'EOF'
          ## 🚀 Affine Cipher CLI ${{ github.ref_name }}

          Cross-platform binaries built with **Zig cross-compiler** — all 7 targets from a single Linux runner.

          ### 📦 Downloads

          | Platform | Architecture | Notes | File |
          |----------|-------------|-------|------|
          | Linux | x64 | glibc (Ubuntu, Debian, CentOS) | `cipher_tool-linux-x64-${{ github.ref_name }}.tar.gz` |
          | Linux | x64 | **musl static** (Alpine, containers, portable) | `cipher_tool-linux-x64-static-${{ github.ref_name }}.tar.gz` |
          | Linux | ARM64 | glibc (Raspberry Pi 4, AWS Graviton) | `cipher_tool-linux-arm64-${{ github.ref_name }}.tar.gz` |
          | Linux | ARM64 | **musl static** (ARM portable) | `cipher_tool-linux-arm64-static-${{ github.ref_name }}.tar.gz` |
          | macOS | x64 | Intel Mac | `cipher_tool-macos-x64-${{ github.ref_name }}.tar.gz` |
          | macOS | ARM64 | Apple Silicon (M1/M2/M3) | `cipher_tool-macos-arm64-${{ github.ref_name }}.tar.gz` |
          | Windows | x64 | MinGW-w64 | `cipher_tool-windows-x64-${{ github.ref_name }}.zip` |

          ### 🔒 Integrity Verification

          Every release includes `SHA256SUMS.txt`. Verify your download:

          ```bash
          # Download the checksum file, then:
          sha256sum -c SHA256SUMS.txt
          ```

          ### 📝 Installation

          **Linux / macOS:**
          ```bash
          tar -xzf cipher_tool-*.tar.gz
          cd cipher_tool-*
          ./cipher_tool --help

          # Optional: install to PATH
          sudo cp cipher_tool /usr/local/bin/
          ```

          **Windows (PowerShell):**
          ```powershell
          Expand-Archive cipher_tool-windows-x64-${{ github.ref_name }}.zip
          cd cipher_tool-windows-x64-${{ github.ref_name }}
          .\cipher_tool.exe --help
          ```

          ### 🛠️ Build Info

          - **Cross-compiler**: Zig $(zig version)
          - **C++ Standard**: C++20
          - **Optimization**: -O2 (release)
          - **Static linking**: musl variants (no libc dependency)
          EOF

          # Append changelog link if we have a previous tag
          if [ -n "$PREV" ]; then
            echo "" >> release_notes.md
            echo "**Full Changelog**: https://github.com/${{ github.repository }}/compare/${PREV}...${VERSION}" >> release_notes.md
          fi

          echo "=== Release notes preview ==="
          cat release_notes.md

      - name: Create GitHub Release
        uses: softprops/action-gh-release@v2
        with:
          name: Release ${{ github.ref_name }}
          body_path: release_notes.md
          files: |
            ./release-assets/*.tar.gz
            ./release-assets/*.zip
            ./release-assets/SHA256SUMS.txt
          draft: false
          prerelease: ${{ contains(github.ref_name, '-rc') || contains(github.ref_name, '-beta') || contains(github.ref_name, '-alpha') }}
          generate_release_notes: false
