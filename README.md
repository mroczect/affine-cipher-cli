# Affine Cipher CLI

A C++20 command-line program for encrypting, decrypting, and validating keys using the Affine Cipher.

This program is part of the GalonKu PBL project. It is used to generate and verify invoice tokens.

## How It Works

The cipher uses two formulas:

- Encryption: `E(x) = (a × x + b) mod 26`
- Decryption: `D(y) = a⁻¹ × (y - b) mod 26`

The key `a` must be coprime with 26 so that decryption is possible.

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
