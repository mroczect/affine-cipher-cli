# Affine Cipher CLI

[![CI](https://github.com/mroczect/affine-cipher-cli/actions/workflows/ci.yml/badge.svg)](https://github.com/mroczect/affine-cipher-cli/actions/workflows/build.yml)
[![Release](https://img.shields.io/github/v/release/mroczect/affine-cipher-cli)](https://github.com/mroczect/affine-cipher-cli/releases)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)

A C++20 command-line tool for encrypting, decrypting, and validating keys using the Affine cipher. Cross-platform binaries built with Zig for Linux, macOS, and Windows.

Developed as the invoice-token verification component for the [GalonKu](https://github.com/mroczect/affine-cipher-cli) PBL project. The CLI is driven by a separate C++ simulation that generates and verifies invoice tokens without touching PHP or MySQL.

---

## Contents

- [Overview](#overview)
- [Installation](#installation)
- [Build from source](#build-from-source)
- [Usage](#usage)
- [CLI reference](#cli-reference)
- [C++ API](#c-api)
- [GalonKu integration](#galonku-integration)
- [Tests](#tests)
- [Release builds](#release-builds)
- [Troubleshooting](#troubleshooting)
- [Security notes](#security-notes)
- [Project layout](#project-layout)
- [License](#license)

---

## Overview

### What it does

| Command    | Purpose                                                    |
| ---------- | ---------------------------------------------------------- |
| `validate` | Check whether the multiplicative key `a` is coprime to 26. |
| `encrypt`  | Transform plaintext with the key pair `(a, b)`.            |
| `decrypt`  | Invert the transformation using the same key pair.         |

### Cipher math

For a plaintext letter with numeric value `x` (A=0, B=1, ..., Z=25):

- **Encrypt:** `E(x) = (a·x + b) mod 26`
- **Decrypt:** `D(y) = a⁻¹·(y - b) mod 26`

The key `a` must satisfy `gcd(a, 26) = 1` so that the modular inverse `a⁻¹` exists. The value `b` has no such restriction.

### Character handling

- Input letters may be uppercase or lowercase.
- Output letters are always uppercase.
- Digits, punctuation, whitespace, and other non-ASCII-letter bytes pass through unchanged.
- No Unicode normalization is performed.

Example: `Virus-42` with key `(15, 4)` produces `HUZSO-42`.

---

## Installation

### Linux / macOS / WSL

```bash
curl -fsSL https://raw.githubusercontent.com/mroczect/affine-cipher-cli/master/scripts/install.sh | sh
```

Or with `wget`:

```bash
wget -qO- https://raw.githubusercontent.com/mroczect/affine-cipher-cli/master/scripts/install.sh | sh
```

Install to a custom prefix:

```bash
curl -fsSL https://raw.githubusercontent.com/mroczect/affine-cipher-cli/master/scripts/install.sh | PREFIX=$HOME/.local sh
```

The default install directory is `/usr/local/bin` when writable; otherwise the script falls back to `$HOME/.local/bin` or prompts for `sudo`.

### Windows (PowerShell)

```powershell
iwr -useb https://raw.githubusercontent.com/mroczect/affine-cipher-cli/master/scripts/install.ps1 | iex
```

If the execution policy blocks the script:

```powershell
Set-ExecutionPolicy Bypass -Scope Process -Force
iwr -useb https://raw.githubusercontent.com/mroczect/affine-cipher-cli/master/scripts/install.ps1 | iex
```

### Windows (CMD)

```cmd
curl.exe -fsSL -o install.bat https://raw.githubusercontent.com/mroczect/affine-cipher-cli/master/scripts/install.bat && install.bat
```

### Manual download

Pre-built binaries are published on the [GitHub Releases page](https://github.com/mroczect/affine-cipher-cli/releases).

| Platform                    | Archive                                           |
| --------------------------- | ------------------------------------------------- |
| Linux x86-64 (glibc)        | `cipher_tool-x86_64-linux-gnu-<version>.tar.gz`   |
| Linux x86-64 (musl, static) | `cipher_tool-x86_64-linux-musl-<version>.tar.gz`  |
| Linux ARM64 (glibc)         | `cipher_tool-aarch64-linux-gnu-<version>.tar.gz`  |
| Linux ARM64 (musl, static)  | `cipher_tool-aarch64-linux-musl-<version>.tar.gz` |
| macOS Intel                 | `cipher_tool-x86_64-macos-<version>.tar.gz`       |
| macOS Apple Silicon         | `cipher_tool-aarch64-macos-<version>.tar.gz`      |
| Windows x86-64 (MinGW)      | `cipher_tool-x86_64-windows-gnu-<version>.zip`    |

Each archive contains the binary, `README.md`, `LICENSE`, and `CHANGELOG.md`.

### Verify the installation

```bash
cipher_tool --help
```

Expected output:

```
Usage:
  cipher_tool validate <a>
  cipher_tool encrypt <text> <a> <b>
  cipher_tool decrypt <text> <a> <b>
```

### Uninstall

```bash
# Linux / macOS
sudo rm "$(which cipher_tool)"

# Windows (PowerShell)
Remove-Item (Get-Command cipher_tool.exe).Source
```

---

## Build from source

### Requirements

- A C++20 compiler: GCC 10+, Clang 12+, or Apple Clang 14+.
- GNU Make.
- Bash (for the test runner).

### Build

```bash
git clone https://github.com/mroczect/affine-cipher-cli.git
cd affine-cipher-cli
make
```

The default target produces `build/cipher_tool`.

Override the compiler:

```bash
make CXX=clang++
```

Override flags:

```bash
make CXXFLAGS="-std=c++20 -Wall -Wextra -Wpedantic -O2"
```

### Debug build with sanitizers

```bash
make debug       # builds build/cipher_tool_debug with ASan + UBSan
make test-debug  # runs CLI tests against the debug binary
```

### Run all tests

```bash
make test        # CLI tests + GalonKu integration
make test-cli    # CLI tests only
make test-flow   # GalonKu integration only
```

---

## Usage

### Validate a key

```bash
cipher_tool validate 15
```

```
VALID
  a          : 15
  gcd(a,26)  : 1
  invers a   : 7
  cek        : 15 * 7 mod 26 = 1
```

Invalid key:

```bash
cipher_tool validate 6
```

```
INVALID
  a          : 6
  gcd(a,26)  : 2
  alasan     : a harus relatif prima terhadap 26
```

### Encrypt

```bash
cipher_tool encrypt VIRUS 15 4
```

```
ENCRYPT
  input      : VIRUS
  kunci      : a=15, b=4
  hasil      : HUZSO
```

Quoted plaintext with spaces and digits:

```bash
cipher_tool encrypt "Virus-42" 15 4
```

```
ENCRYPT
  input      : Virus-42
  kunci      : a=15, b=4
  hasil      : HUZSO-42
```

### Decrypt

```bash
cipher_tool decrypt HUZSO 15 4
```

```
DECRYPT
  input      : HUZSO
  kunci      : a=15, b=4
  invers a   : 7
  hasil      : VIRUS
```

---

## CLI reference

### Exit codes

| Code | Meaning                                                                                     |
| ---: | ------------------------------------------------------------------------------------------- |
|  `0` | Success. For `validate`, the key is valid.                                                  |
|  `1` | Argument error: missing command, unknown command, wrong argument count, or invalid integer. |
|  `2` | Cipher error: `gcd(a, 26) != 1`, so no modular inverse exists.                              |

### Integer parsing

The CLI uses `std::from_chars` (base 10, no locale):

- Empty strings are rejected.
- Non-numeric characters are rejected.
- Trailing characters are rejected (`42x` is not accepted as `42`).
- Values outside the range of `int` are rejected.
- Negative integers are accepted and normalized modulo 26.

### Output contract

The `encrypt` and `decrypt` commands emit a stable marker line:

```
hasil      : <value>
```

Downstream tools (e.g. `galonku_flow`) `grep` for this marker. Integrators should parse this line rather than relying on other output formatting.

---

## C++ API

The headers in `src/` expose source-level C++ interfaces. The repository builds a CLI binary; there is no separately packaged library. To reuse the API, include the headers and compile the matching `.cpp` files into your own program.

### `mod.hpp` — Modular arithmetic

```cpp
namespace mod {
    constexpr int positive(int a, int m) noexcept;
    constexpr int gcd(int a, int b) noexcept;
    constexpr bool isCoprime(int a, int m) noexcept;
    std::optional<int> inverse(int a, int m) noexcept;
}
```

- `positive(a, m)` returns the Euclidean remainder in `[0, m)`. Unlike the C++ `%` operator, the result is non-negative for a positive modulus.
- `gcd(a, b)` returns the greatest common divisor (iterative Euclidean algorithm, handles negative inputs).
- `isCoprime(a, m)` is `gcd(a, m) == 1`.
- `inverse(a, m)` returns `a⁻¹ mod m` via extended Euclid, or `std::nullopt` when no inverse exists.

### `affine.hpp` — Cipher logic

```cpp
namespace affine {
    constexpr int ALPHABET = 26;

    struct Key { int a; int b; int aInv; };

    std::optional<Key> makeKey(int a, int b) noexcept;
    std::string encrypt(std::string_view plain, const Key& key);
    std::string decrypt(std::string_view cipher, const Key& key);
}
```

- `Key` stores the normalized `(a, b)` pair and the cached modular inverse of `a`.
- `makeKey(a, b)` validates the key and returns `std::nullopt` when `a` is not coprime to 26.
- `encrypt` and `decrypt` are pure functions over the input string.

### Example

```cpp
#include "affine.hpp"
#include <iostream>

int main() {
    auto key = affine::makeKey(15, 4);
    if (!key) { std::cerr << "invalid key\n"; return 1; }

    std::string enc = affine::encrypt("VIRUS", *key);
    std::string dec = affine::decrypt(enc, *key);

    std::cout << enc << '\n';  // HUZSO
    std::cout << dec << '\n';  // VIRUS
}
```

Compile with:

```bash
c++ -std=c++20 -Wall -Wextra -Wpedantic -Isrc \
    example.cpp src/affine.cpp src/mod.cpp -o example
```

---

## GalonKu integration

`tests/galonku-flow/` contains a C++ simulation of the invoice-token verification flow used by the GalonKu application. It drives the real `cipher_tool` binary via `popen()` rather than mocking the cipher.

### Flow

1. **Agent step.** Read order `id` from `orders.txt`, build `ORD<id>`, encrypt with the fixed demo key `(a=15, b=4)`, print the token.
2. **Admin step.** Decrypt the token, verify the `ORD` prefix, parse the numeric `id`, look the order up in `orders.txt`, print `VALID` or `INVALID` with a reason.

### Run the simulation

```bash
make                                  # build the main cipher_tool
make -C tests/galonku-flow            # build the simulator
./tests/galonku-flow/build/galonku_flow 42
```

Output:

```
agent   order     #42
agent   invoice   INV-2026-11-17-42
agent   token     GZX42

admin   verify    GZX42
admin   decrypt   ORD42
admin   lookup    #42
admin   result    VALID
admin   customer  Riverside Depot
admin   total     Rp 19000
```

Verify a token directly:

```bash
./tests/galonku-flow/build/galonku_flow --verify GZX42
```

### Simulation exit codes

| Code | Meaning                                                               |
| ---: | --------------------------------------------------------------------- |
|  `0` | Order is valid.                                                       |
|  `1` | Bad arguments, missing fixture, or order not found in the agent step. |
|  `2` | `cipher_tool` encryption failed or its output could not be parsed.    |
|  `3` | Admin verification rejected the token.                                |

The simulation does not execute PHP, connect to MySQL, or model authentication. It validates the CLI contract that the PHP application depends on.

---

## Tests

```bash
make test         # all tests
make test-cli     # CLI tests only
make test-flow    # integration tests only
make test-debug   # CLI tests against the ASan+UBSan build
```

The CLI suite covers:

- `--help` and `-h`
- valid / invalid keys, key normalization
- encryption and decryption of mixed-case input
- preservation of digits and punctuation
- missing command, unknown command, malformed integers
- integer overflow and trailing characters

The GalonKu suite covers:

- full agent→admin flow for valid orders
- tampered tokens, garbage tokens, non-existent orders
- malformed order IDs (negative, overflow, trailing characters)
- shell injection guard (metacharacters in tokens are treated as data, not executed)

---

## Release builds

`scripts/build-release.sh` cross-compiles all release targets from a single Linux host using Zig.

### Requirements

- Zig on `PATH` (or set the `ZIG` environment variable).
- `tar`, `zip`, `sha256sum`.

### Run

```bash
./scripts/build-release.sh vX.Y.Z
```

Artifacts land in `dist/`:

| Target               | Archive   |
| -------------------- | --------- |
| `x86_64-linux-gnu`   | `.tar.gz` |
| `x86_64-linux-musl`  | `.tar.gz` |
| `aarch64-linux-gnu`  | `.tar.gz` |
| `aarch64-linux-musl` | `.tar.gz` |
| `x86_64-macos`       | `.tar.gz` |
| `aarch64-macos`      | `.tar.gz` |
| `x86_64-windows-gnu` | `.zip`    |

A `SHA256SUMS.txt` manifest is generated alongside the archives.

---

## Troubleshooting

### `cipher_tool: command not found`

The install directory is not on `PATH`. Add it to your shell profile:

```bash
echo 'export PATH="$HOME/.local/bin:$PATH"' >> ~/.bashrc
source ~/.bashrc
```

### `GLIBC_X.YY not found`

The glibc build requires a compatible GNU C library. Use the musl (static) archive instead:

```bash
curl -fsSL https://raw.githubusercontent.com/mroczect/affine-cipher-cli/master/scripts/install.sh | sh -s -- --target musl
```

### `Permission denied`

Make sure the executable bit is set:

```bash
chmod +x ./cipher_tool
```

### `make: command not found`

Install GNU Make and a C++20 compiler. On Windows, use MSYS2 UCRT64:

```bash
pacman -S make mingw-w64-ucrt-x86_64-gcc
```

### `make test-flow` cannot find `cipher_tool`

Build the main binary first:

```bash
make
make test-flow
```

The flow simulator resolves `build/cipher_tool` relative to the repository root.

---

## Security notes

The Affine cipher is a classical monoalphabetic substitution. It is useful for learning modular arithmetic and for demonstrating reversible text transformations. **It is not suitable for protecting passwords, personal data, payment information, authentication tokens, or any other sensitive content.**

The cipher provides no authentication or tamper protection. Anyone who can infer or obtain the key can reverse the transformation, and a valid-looking ciphertext can be constructed without proving its origin. The fixed key used by the GalonKu simulation is a demonstration key, not a secret-management mechanism.

For real application security, use a modern authenticated construction (e.g. AEAD with a managed key store) and keep keys out of source code. Do not treat the CLI's output as a cryptographic signature or as proof that an invoice is genuine.

---

## Project layout

```
affine-cipher-cli/
├── CHANGELOG.md
├── LICENSE
├── Makefile
├── README.md
├── scripts/
│   ├── build-release.sh    # Zig cross-compile to all targets
│   ├── install.sh          # Linux / macOS / WSL installer
│   ├── install.ps1         # PowerShell installer (cross-platform)
│   ├── install.bat         # Windows CMD installer
│   └── install.cmd         # CMD wrapper
├── src/
│   ├── affine.cpp / .hpp   # Cipher logic, Key struct
│   ├── cli.cpp / .hpp      # Argument parser, dispatch
│   ├── main.cpp            # Entry point
│   └── mod.cpp / .hpp      # Modular arithmetic primitives
└── tests/
    ├── run_tests.sh        # CLI test runner
    └── galonku-flow/       # Integration simulation
        ├── Makefile
        ├── README.md
        ├── orders.txt      # Fixture data
        ├── run_tests.sh
        └── src/            # Modular simulator sources
```

`build/` and `dist/` are generated directories and are not committed.

---

## License

This project is licensed under the [MIT License](LICENSE).
