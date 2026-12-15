# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

## [2.0.0] — 2026-12-16

### Added

- **Cross-platform installer scripts** — one-command installation for all major platforms:
  - `scripts/install.sh` — Linux, macOS, Unix, WSL (auto-detects OS/arch, uses curl/wget)
  - `scripts/install.ps1` — PowerShell (cross-platform: Windows, macOS, Linux)
  - `scripts/install.bat` — Windows CMD
  - `scripts/install.cmd` — Simple CMD wrapper
- **Zig cross-compiler integration** — build all 7 target platforms from a single Linux runner:
  - `x86_64-linux-gnu` (glibc — Ubuntu, Debian, CentOS)
  - `x86_64-linux-musl` (static — Alpine, containers, portable)
  - `aarch64-linux-gnu` (Raspberry Pi 4, AWS Graviton)
  - `aarch64-linux-musl` (ARM static, portable)
  - `x86_64-macos` (Intel Mac)
  - `aarch64-macos` (Apple Silicon M1/M2/M3)
  - `x86_64-windows-gnu` (Windows 10/11 64-bit, MinGW)
- **`-h` / `--help` CLI command** — prints usage to stdout and exits with code 0 (POSIX convention).
- **`LICENSE` file** — added to repository root.
- **`CHANGELOG.md`** — full project history following Keep a Changelog format.

### Changed

- **Complete CI/CD overhaul** — replaced multi-OS matrix with single Linux runner + Zig cross-compile.
  - Build time reduced from ~10-15 minutes to ~3 minutes.
  - macOS queue issues eliminated (no more stuck runners).
  - Added static musl builds for maximum Linux portability.
- **README reorganization** — split into `README.md` (Markdown) and `README` (legacy).
  - New installation section with one-liner commands for all platforms.
  - Added download table linking to GitHub Releases.
- **Release workflow** — now aggregates 8 artifacts (7 binaries + `SHA256SUMS.txt`) into a single GitHub Release with auto-generated notes.

### Fixed

- **Zig installation in GitHub Actions** — switched to `goto-bus-stop/setup-zig@v2` action for reliable, cached Zig setup (eliminates `zig: command not found` errors).
- **Release artifact structure** — flattened nested directories from `download-artifact@v4`.
- **Changelog link in release notes** — safe fallback when no previous tag exists.

### Removed

- **Legacy monolithic `tests/galonku-flow/main.cpp`** — replaced by modular `src/` structure (from 1.x series).
- **macOS native build job** — now cross-compiled from Linux via Zig.
- **Windows native build job** — now cross-compiled from Linux via Zig.

### Migration Guide from 1.x

No breaking changes to CLI or cipher behavior. The upgrade is transparent:

```bash
# Reinstall with the new installer
curl -fsSL https://raw.githubusercontent.com/mroczect/affine-cipher-cli/master/scripts/install.sh | sh

# Or download the correct binary for your platform from:
# https://github.com/mroczect/affine-cipher-cli/releases/tag/v2.0.0
```

````

If you were building from source, nothing changes — `make` still works as before.

## [1.0.0] — 2026-12-15

Initial release.

### Added

- **`cipher_tool` CLI** with three subcommands: `validate`, `encrypt`, `decrypt`.
- **Modular arithmetic primitives** (`mod` namespace): `positive`, `gcd`, `isCoprime`, `inverse`.
- **`Key` struct** with `makeKey()` factory enforcing parse-don't-validate invariants.
- **Affine cipher module** with case-insensitive input, uppercase output, and non-alpha passthrough.
- **`galonku-flow` simulation** — end-to-end invoice token verification driver.
- **Comprehensive test suites**: 13 CLI scenarios + 17 `galonku-flow` scenarios.
- **Makefile** with targets: `all`, `clean`, `test`, `test-cli`, `test-flow`, `debug`, `test-debug`.
- **Doxygen-style module documentation** across all source files.

## Commit History

Full commit log for this project:

```
990420d docs: update README.md with installation instructions
1c6b21e feat: add cross-platform installer scripts
ab47777 chore: update build-release.sh
2cff489 fix(ci): use goto-bus-stop/setup-zig action for reliable Zig install
254ca96 ci(release): add zig for cross compile
c4ecc89 docs: create README.md
45960bf chore: add LICENSE
4836a8a docs: add CHANGELOG.md following Keep a Changelog format
5c8f84c feat(cli): add -h/--help command support
e0e3a1f ci: fix not compile
31c21f9 ci(release): add release 1.0.0
591b6da refactor(tests): replace CLI suite with galonku-flow scenarios
7d5c803 docs(tests): rewrite galonku-flow README in English
ae5e397 refactor(tests): delegate test target to run_tests.sh
9dced9b refactor(tests): align output columns, drop verbose prefix
0fa9000 chore(tests): use English customer names in orders fixture
5b343c6 docs: rewrite README in English, add module list and output format
76e81e5 docs(makefile): explain compiler flags and build targets
eefbac7 docs(main): document thin entry point for testability
bde824c docs(cli): document parse/handle/run structure and exit codes
3ea0243 docs(cli): document run() contract and output format
c762c9a docs(affine): document case handling and per-char transforms
b320b60 docs(affine): document cipher math and Key invariants
562fcaf docs(mod): derive extended Euclidean step mathematically
ba5a881 docs(mod): document modulo primitives with cost and examples
5452c15 chore: add .gitignore and galonku-flow simulation
cfb337a chore: ignore velodiff and build artifacts
9fb02ad init: affine cipher cli in C++
```

[Unreleased]: https://github.com/mroczect/affine-cipher-cli/compare/v2.0.0...HEAD
[2.0.0]: https://github.com/mroczect/affine-cipher-cli/compare/v1.0.0...v2.0.0
[1.0.0]: https://github.com/mroczect/affine-cipher-cli/releases/tag/v1.0.0

````

---

## File: Release Notes untuk v2.0.0

Ini akan auto-generate oleh workflow Anda, tapi berikut versi yang bisa Anda pakai manual atau override:

````markdown
## 🚀 Affine Cipher CLI v2.0.0

Major release with **cross-platform binary distribution** and **one-liner installers**. Built with Zig cross-compiler — 7 platforms from a single Linux runner.

### 🎯 Highlights

- **7 pre-built binaries** for Linux, macOS, and Windows (x64 + ARM64)
- **One-command installers** for every platform (curl / PowerShell / CMD)
- **Static musl builds** — run on Alpine, containers, and any Linux without glibc issues
- **~3 minute CI builds** (down from ~15 minutes) via Zig cross-compile
- **`-h` / `--help`** CLI flag (finally!)

### 📦 Downloads

| Platform | Architecture | Notes                                          | File                                           |
| -------- | ------------ | ---------------------------------------------- | ---------------------------------------------- |
| Linux    | x64          | glibc (Ubuntu, Debian, CentOS)                 | `cipher_tool-x86_64-linux-gnu-v2.0.0.tar.gz`   |
| Linux    | x64          | **musl static** (Alpine, containers, portable) | `cipher_tool-x86_64-linux-musl-v2.0.0.tar.gz`  |
| Linux    | ARM64        | glibc (Raspberry Pi 4, AWS Graviton)           | `cipher_tool-aarch64-linux-gnu-v2.0.0.tar.gz`  |
| Linux    | ARM64        | **musl static** (ARM portable)                 | `cipher_tool-aarch64-linux-musl-v2.0.0.tar.gz` |
| macOS    | x64          | Intel Mac (2019 and earlier)                   | `cipher_tool-x86_64-macos-v2.0.0.tar.gz`       |
| macOS    | ARM64        | Apple Silicon (M1/M2/M3)                       | `cipher_tool-aarch64-macos-v2.0.0.tar.gz`      |
| Windows  | x64          | MinGW-w64                                      | `cipher_tool-x86_64-windows-gnu-v2.0.0.zip`    |

Every release also includes `SHA256SUMS.txt` for integrity verification.

### ⚡ Quick Install

**Linux / macOS / WSL:**

```bash
curl -fsSL https://raw.githubusercontent.com/mroczect/affine-cipher-cli/master/scripts/install.sh | sh
```
````

**Windows (PowerShell):**

```powershell
iwr -useb https://raw.githubusercontent.com/mroczect/affine-cipher-cli/master/scripts/install.ps1 | iex
```

**Windows (CMD):**

```cmd
curl -fsSL -o install.bat https://raw.githubusercontent.com/mroczect/affine-cipher-cli/master/scripts/install.bat && install.bat
```

### 🔒 Verification

```bash
# Download SHA256SUMS.txt, then:
sha256sum -c SHA256SUMS.txt
```

### 📝 Manual Installation

**Linux / macOS:**

```bash
tar -xzf cipher_tool-*.tar.gz
sudo mv cipher_tool-*/cipher_tool /usr/local/bin/
cipher_tool --help
```

**Windows (PowerShell):**

```powershell
Expand-Archive cipher_tool-windows-*.zip
Move-Item cipher_tool-*/cipher_tool.exe C:\Windows\System32\
cipher_tool.exe --help
```

### 🆕 What's New

#### 1. One-Command Installers

New `scripts/` directory with installers for every platform:

- Auto-detect OS and architecture
- Fetch latest release from GitHub API
- Download and install binary to `PATH`
- Handle permissions (sudo when needed)
- Verify installation

```bash
# Install specific version
curl -fsSL https://raw.githubusercontent.com/mroczect/affine-cipher-cli/master/scripts/install.sh | sh -s -- v2.0.0

# Install to custom location
curl -fsSL https://raw.githubusercontent.com/mroczect/affine-cipher-cli/master/scripts/install.sh | PREFIX=$HOME/.local sh
```

#### 2. Zig Cross-Compile Pipeline

Replaced the fragile 3-runner matrix (Linux + macOS + Windows) with a single Linux runner that cross-compiles to all 7 targets using Zig. Benefits:

- No more stuck macOS runners
- No more Windows MSYS2 setup issues
- Static musl builds for maximum portability
- Build time: ~3 minutes total

#### 3. `-h` / `--help` Support

```bash
$ cipher_tool --help
Usage:
  cipher_tool validate <a>
  cipher_tool encrypt <text> <a> <b>
  cipher_tool decrypt <text> <a> <b>
```

Exits with code 0 (POSIX convention) — fixes the `[help]` and `[short help]` test failures from 1.x.

#### 4. LICENSE File

Added to repository root for proper open-source compliance.

### 🔄 Migration from v1.0.0

**No breaking changes.** The upgrade is transparent.

- **CLI users**: just reinstall with the new installer (see Quick Install above)
- **Source builders**: `make` still works exactly the same
- **Integrators**: cipher behavior, output format, and exit codes unchanged

### 🐛 Fixed

- Zig installation in GitHub Actions (switched to `goto-bus-stop/setup-zig@v2`)
- Release artifact structure (flattened nested directories)
- Changelog link in release notes (safe fallback for first release)

### 🛠️ Build Info

- **Cross-compiler**: Zig 0.13.0
- **C++ Standard**: C++20
- **Optimization**: -O2 (release)
- **Static linking**: musl variants (no libc dependency)
- **Total targets**: 7 (up from 3 in v1.0.0)

### 📊 Stats

| Metric              | v1.0.0             | v2.0.0 |
| ------------------- | ------------------ | ------ |
| Platform binaries   | 3                  | 7      |
| Build time (CI)     | ~15 min            | ~3 min |
| Installer scripts   | 0                  | 4      |
| Static Linux builds | ❌                 | ✅     |
| ARM64 support       | ❌                 | ✅     |
| CI reliability      | macOS queue issues | Stable |

**Full Changelog**: https://github.com/mroczect/affine-cipher-cli/compare/v1.0.0...v2.0.0
