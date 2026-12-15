# GalonKu Invoice Flow — Simulation

Standalone C++ simulation of the invoice token verification flow used by
the GalonKu PHP + MySQL application. The simulation drives the real
`cipher_tool` binary from the parent repository (via `popen()`) — the
cipher calls are not mocked.

## What is simulated

Two PHP endpoints are reimplemented as a single driver:

- **Agent** — `agent/invoice.php` in the real app.
  Reads an order, encrypts `ORD<id>` with the Affine cipher (key a=15, b=4),
  and prints the resulting token on the invoice.

- **Admin** — `admin/verifikasi_token.php` in the real app.
  Receives a token, decrypts it with the same key, extracts the order id
  from the `ORD<id>` plaintext, and looks up the order in the database.
  Reports VALID or INVALID with a reason.

The C++ driver replaces two things from the PHP app:

- MySQL `orders` table → `orders.txt` (CSV, same schema)
- PHP `shell_exec()` call → C++ `popen()`

Everything else (encryption, decryption, token parsing, validation logic,
exit codes) runs through the same `cipher_tool` binary that the PHP app
would use in production.

## Files

| File         | Purpose                                              |
| ------------ | ---------------------------------------------------- |
| `main.cpp`   | Driver: argument parsing, flow orchestration, output |
| `orders.txt` | Simulated `orders` table (CSV)                       |
| `Makefile`   | Build rules                                          |

## Prerequisite

Build the parent `cipher_tool` first:

    cd ../..
    make

## Build

    cd tests/galonku-flow
    make

Produces `build/galonku_flow`.

## Usage

    ./build/galonku_flow <id_order>         # agent + admin flow
    ./build/galonku_flow --verify <token>   # admin verification only

### Arguments

| Argument           | Description                                                                                |
| ------------------ | ------------------------------------------------------------------------------------------ |
| `<id_order>`       | Order id (positive integer). Runs the full flow: agent generates token, admin verifies it. |
| `--verify <token>` | Skips agent step. Runs admin verification on the provided token.                           |
| `-h`, `--help`     | Print usage and exit 0.                                                                    |

## Exit codes

| Code | Meaning                                                           |
| ---- | ----------------------------------------------------------------- |
| 0    | Verification passed (VALID)                                       |
| 1    | Bad arguments, missing files, or order id not found in agent step |
| 2    | `cipher_tool` failed during agent encryption step                 |
| 3    | Admin verification returned INVALID                               |

## Sample output

### Full flow, order 42 (VALID)

    $ ./build/galonku_flow 42
    agent   order     #42
    agent   invoice   INV-2026-11-17-42
    agent   token     GZX42

    admin   verify    GZX42
    admin   decrypt   ORD42
    admin   lookup    #42
    admin   result    VALID
    admin   customer  Wijaya Depot
    admin   total     Rp 19000

### Admin-only verify, valid token

    $ ./build/galonku_flow --verify GZX42
    admin   verify    GZX42
    admin   decrypt   ORD42
    admin   lookup    #42
    admin   result    VALID
    admin   customer  Wijaya Depot
    admin   total     Rp 19000

### Tampered token

    $ ./build/galonku_flow --verify HZX42
    admin   verify    HZX42
    admin   decrypt   VRD42
    admin   result    INVALID (prefix not ORD)

### Non-existent order

    $ ./build/galonku_flow --verify GZX99
    admin   verify    GZX99
    admin   decrypt   ORD99
    admin   lookup    #99
    admin   result    INVALID (order not found)

### Agent step with unknown order

    $ ./build/galonku_flow 999
    agent   order     #999
    agent   result    ERROR (order not found)

## Output format

Every log line is aligned into three columns:

    <role><padding><key><padding><value>

- `role` — 8 characters, left-aligned. One of: `agent`, `admin`
- `key` — 10 characters, left-aligned
- `value` — free-form text

Result lines (`agent result`, `admin result`) are the canonical outcome
lines. Any line with an `INVALID` or `ERROR` value should be treated as
a failure; the corresponding exit code is 1, 2, or 3.

## Running all test scenarios

    make test

Runs 12 scenarios and asserts on both exit code and output substring.
Scenarios that expect INVALID or ERROR have non-zero expected exit codes
(1, 2, or 3); the script counts those as PASS if the exit code matches.

Expected output:

    PASS [full flow order 42]
    PASS [full flow order 43]
    PASS [verify valid token]
    PASS [verify tampered token]
    PASS [verify garbage token]
    PASS [verify non-existent order]
    PASS [agent unknown order]
    PASS [no args]
    PASS [help]
    PASS [invalid id]
    PASS [negative id]
    PASS [verify missing token]

    Result: 12 passed, 0 failed

## What is NOT simulated

- The PHP files themselves (`agent/invoice.php`, `admin/verifikasi_token.php`)
  are not executed. They are documented here for context only.
- MySQL is not touched. `orders.txt` stands in for the `orders` table.
- Authentication, session, and login state are not modeled.
- No file uploads, no user input beyond argv.

## Why this simulation exists

It demonstrates that `cipher_tool` is integration-ready:

- The token printed by `agent` step uses the exact encryption path
  that `agent/invoice.php` would call in production.
- The `admin` step exercises the exact decrypt-parse-lookup sequence
  from `admin/verifikasi_token.php`.
- If the same tokens and IDs are used, the C++ simulation and the PHP
  application produce identical results.

The simulation does not prove the PHP files work end-to-end — it proves
the underlying cipher tool has the right CLI contract and exit codes for
that integration.
