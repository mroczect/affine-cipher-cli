# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added

- **`-h` / `--help` CLI command** — prints usage to stdout and exits with code 0,
  conforming to POSIX CLI conventions and passing the `[help]` / `[short help]`
  tests.

### Fixed

- **CI build failure** — compilation error in release workflow resolved.

### CI

- **GitHub Actions release workflow** — automated cross-platform release
  (Linux, macOS, Windows x64) triggered on version tags (`v*`).
- **GitHub Actions build workflow** — continuous integration across
  Ubuntu (g++), macOS (clang++), and Windows (MSYS2 UCRT64).

## [1.0.0] — 2026-12-16

Initial public release of the Affine Cipher CLI tool.

### Added

- **`cipher_tool` CLI** — command-line Affine cipher over the 26-letter Latin
  alphabet with three subcommands:
  - `validate <a>` — verify key component `a` is coprime to 26
  - `encrypt <text> <a> <b>` — apply `c = (a * p + b) mod 26`
  - `decrypt <text> <a> <b>` — apply `p = a⁻¹ * (c - b) mod 26`
- **Modular arithmetic primitives** (`mod` namespace):
  - `positive(a, m)` — Euclidean remainder in `[0, m)` (handles negative dividends)
  - `gcd(a, b)` — iterative greatest common divisor
  - `isCoprime(a, m)` — coprimality test for key validation
  - `inverse(a, m)` — modular multiplicative inverse via extended Euclidean
    algorithm, returning `std::optional<int>`
- **`Key` struct** with `makeKey()` factory enforcing _parse-don't-validate_
  invariants: `0 ≤ a, b, aInv < 26` and `(a * aInv) mod 26 == 1`.
- **Affine cipher module** with case-insensitive input, always-uppercase output,
  and verbatim passthrough of non-alphabetic characters (digits, punctuation,
  whitespace preserved — useful for structured tokens like `ORD42`).
- **`galonku-flow` simulation** — end-to-end invoice token verification driver
  simulating the PHP + MySQL GalonKu application:
  - Agent flow: reads order, encrypts `ORD<id>`, prints token on invoice
  - Admin flow: decrypts token, extracts order id, validates against `orders.txt`
  - Drives real `cipher_tool` binary via `popen()` (no mocking)
- **CLI exit code contract**:
  - `0` — success
  - `1` — argument error (missing args, unknown command, unparseable int)
  - `2` — cipher error (invalid key, `gcd(a, 26) ≠ 1`)
- **Machine-parseable output format** — every result includes a stable
  `hasil      : <value>` marker line for downstream tool integration.
- **Comprehensive test suites**:
  - 13 CLI scenarios (help, valid/invalid keys, encrypt/decrypt, error paths,
    integer overflow)
  - 17 `galonku-flow` scenarios (full flow, verify-only, tampered tokens,
    missing orders, malformed IDs)
- **Makefile** with targets: `all`, `clean`, `test`, `test-cli`, `test-flow`,
  `debug` (AddressSanitizer + UBSan), `test-debug`.

### Documentation

- **Full Doxygen-style module documentation** across all source files:
  - `mod.hpp` — cost analysis (`O(1)`, `O(log n)`), precondition notes,
    mathematical derivations of the extended Euclidean step, and worked
    examples for every function.
  - `affine.hpp` — cipher mathematics, `Key` invariants, case-handling rules,
    and per-character transform documentation.
  - `cli.hpp` — `run()` contract, exit code semantics, output format spec.
  - `main.cpp` — thin entry point rationale (testability via synthetic `argv`).
- **README** — rewritten in English with build instructions, subcommand
  reference, exit code table, output format examples, and module map.
- **`galonku-flow/README.md`** — end-to-end flow documentation with CLI
  contract, sample outputs (valid, tampered, non-existent order, unknown id),
  exit code reference, and explicit list of what is _not_ simulated.
- **Makefile documentation** — explanation of compiler flags (`-std=c++20`,
  `-Wall -Wextra -Wpedantic -Werror -O2`), sanitizer flags, and target purposes.

### Refactored

- **Test delegation to `run_tests.sh`** — Makefile delegates test execution to
  a dedicated shell script for clearer separation of concerns.
- **Test output alignment** — replaced verbose prefixes with tabular column
  format (`<role> <key> <value>`) for scannable logs.
- **Test fixture names** — migrated Indonesian customer names to English in
  `orders.txt` for international readability.
- **Replaced ad-hoc CLI test suite with `galonku-flow` scenarios** — shifted
  from unit-style CLI assertions to integration-style end-to-end simulation.

### Infrastructure

- **`.gitignore`** — excludes `build/` artifacts, `velodiff/` tool directory,
  and generated binaries.
- **Cross-platform CI matrix** — GitHub Actions running on:
  - `ubuntu-latest` with `g++`
  - `macos-latest` with `clang++`
  - `windows-latest` with MSYS2 UCRT64
- **Release packaging** — per-platform archives with SHA256 checksums and
  auto-generated release notes.

## Commit History

Full commit log for this release:

```

9fb02ad init: affine cipher cli in C++
cfb337a chore: ignore velodiff and build artifacts
5452c15 chore: add .gitignore and galonku-flow simulation
ba5a881 docs(mod): document modulo primitives with cost and examples
562fcaf docs(mod): derive extended Euclidean step mathematically
b320b60 docs(affine): document cipher math and Key invariants
c762c9a docs(affine): document case handling and per-char transforms
3ea0243 docs(cli): document run() contract and output format
bde824c docs(cli): document parse/handle/run structure and exit codes
eefbac7 docs(main): document thin entry point for testability
76e81e5 docs(makefile): explain compiler flags and build targets
5b343c6 docs: rewrite README in English, add module list and output format
0fa9000 chore(tests): use English customer names in orders fixture
9dced9b refactor(tests): align output columns, drop verbose prefix
ae5e397 refactor(tests): delegate test target to run_tests.sh
7d5c803 docs(tests): rewrite galonku-flow README in English
591b6da refactor(tests): replace CLI suite with galonku-flow scenarios
31c21f9 ci(release): add release 1.0.0
e0e3a1f ci: fix not compile
5c8f84c feat(cli): add -h/--help command support

```

[Unreleased]: https://github.com/mroczect/affine-cipher-cli/compare/v1.0.0...HEAD
[1.0.0]: https://github.com/mroczect/affine-cipher-cli/releases/tag/v1.0.0
