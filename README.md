# Affine Cipher CLI

A C++20 command-line program for encrypting, decrypting, and validating keys using the Affine Cipher.

This program is part of the GalonKu PBL project. It is used to generate and verify invoice tokens.

## How It Works

The cipher uses two formulas:

- Encryption: `E(x) = (a × x + b) mod 26`
- Decryption: `D(y) = a⁻¹ × (y - b) mod 26`

The key `a` must be coprime with 26 so that decryption is possible.

## Installation

### Quick Install (Linux, macOS, WSL)

One command detects your OS/architecture and installs the binary:

```bash
curl -fsSL https://raw.githubusercontent.com/mroczect/affine-cipher-cli/master/scripts/install.sh | sh
```

Or with `wget`:

```bash
wget -qO- https://raw.githubusercontent.com/mroczect/affine-cipher-cli/master/scripts/install.sh | sh
```

Install a specific version:

```bash
curl -fsSL https://raw.githubusercontent.com/mroczect/affine-cipher-cli/master/scripts/install.sh | sh -s -- v1.0.8
```

Install to a custom location:

```bash
curl -fsSL https://raw.githubusercontent.com/mroczect/affine-cipher-cli/master/scripts/install.sh | PREFIX=$HOME/.local sh
```

### Windows (PowerShell)

```powershell
iwr -useb https://raw.githubusercontent.com/mroczect/affine-cipher-cli/master/scripts/install.ps1 | iex
```

If execution policy blocks the script:

```powershell
Set-ExecutionPolicy Bypass -Scope Process -Force
iwr -useb https://raw.githubusercontent.com/mroczect/affine-cipher-cli/master/scripts/install.ps1 | iex
```

### Windows (CMD)

```cmd
curl -fsSL -o install.bat https://raw.githubusercontent.com/mroczect/affine-cipher-cli/master/scripts/install.bat && install.bat
```

### Build from Source

Requirements: C++20 compiler (GCC 10+, Clang 12+, MSVC 2019+) and GNU Make.

```bash
git clone https://github.com/mroczect/affine-cipher-cli.git
cd affine-cipher-cli
make
```

The executable is created at `build/cipher_tool`.

### Manual Download

Download the pre-built binary for your platform from the [releases page](https://github.com/mroczect/affine-cipher-cli/releases):

| Platform                | File                                     |
| ----------------------- | ---------------------------------------- |
| Linux x64 (glibc)       | `cipher_tool-x86_64-linux-gnu-*.tar.gz`  |
| Linux x64 (static/musl) | `cipher_tool-x86_64-linux-musl-*.tar.gz` |
| Linux ARM64             | `cipher_tool-aarch64-linux-gnu-*.tar.gz` |
| macOS Intel             | `cipher_tool-x86_64-macos-*.tar.gz`      |
| macOS Apple Silicon     | `cipher_tool-aarch64-macos-*.tar.gz`     |
| Windows x64             | `cipher_tool-x86_64-windows-gnu-*.zip`   |

Extract and move the binary to a directory in your `PATH`:

```bash
# Linux / macOS
tar -xzf cipher_tool-*.tar.gz
sudo mv cipher_tool-*/cipher_tool /usr/local/bin/

# Windows (PowerShell)
Expand-Archive cipher_tool-*.zip
Move-Item cipher_tool-*/cipher_tool.exe C:\Windows\System32\
```

### Verify Installation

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

### Troubleshooting

**`command not found`** — The install directory is not in your `PATH`. Add it:

```bash
# Bash
echo 'export PATH="$HOME/.local/bin:$PATH"' >> ~/.bashrc
source ~/.bashrc

# Zsh
echo 'export PATH="$HOME/.local/bin:$PATH"' >> ~/.zshrc
source ~/.zshrc

# Windows (PowerShell)
[Environment]::SetEnvironmentVariable("Path", $env:Path + ";$env:LOCALAPPDATA\Programs\cipher_tool", "User")
```

**macOS: "cannot be opened because the developer cannot be verified"** — Remove the quarantine flag:

```bash
xattr -d com.apple.quarantine $(which cipher_tool)
```

**Linux: `GLIBC_2.XX not found`** — Use the static (musl) build instead:

```bash
curl -fsSL https://raw.githubusercontent.com/mroczect/affine-cipher-cli/master/scripts/install.sh | sh -s -- --target musl
```

Or download the `*-musl-*` archive from the releases page.

### Uninstall

```bash
# Find the binary location
which cipher_tool

# Remove it
sudo rm $(which cipher_tool)

# Windows (PowerShell)
Remove-Item (Get-Command cipher_tool.exe).Source
```

## Build

Requirements: C++20 compiler and GNU Make.

```bash
make
```

The executable is created at `build/cipher_tool`.

## Usage

**Validate a key:**

```bash
./build/cipher_tool validate 15
```

**Encrypt text:**

```bash
./build/cipher_tool encrypt VIRUS 15 4
```

**Decrypt text:**

```bash
./build/cipher_tool decrypt HUZSO 15 4
```

Example encryption output:

```text
ENCRYPT
  input      : VIRUS
  kunci      : a=15, b=4
  hasil      : HUZSO
```

Letters are converted to uppercase. Numbers, spaces, and punctuation are preserved.

## GalonKu Integration

The `tests/galonku-flow` directory contains a C++ simulation of the GalonKu invoice verification process.

It demonstrates:

- Generating an invoice token from an order ID.
- Encrypting the token using the Affine Cipher.
- Decrypting and verifying the token.
- Checking whether the order exists.

The simulation uses `orders.txt` as sample data. It does not connect directly to PHP or MySQL.

## Tests

Run all tests:

```bash
make test
```

Build with sanitizers:

```bash
make debug
```

Run CLI tests with sanitizers:

```bash
make test-debug
```

## Project Structure

```text
src/                    Affine cipher and CLI implementation
tests/                  CLI tests
tests/galonku-flow/     GalonKu integration simulation
build/                  Compiled binaries
```
