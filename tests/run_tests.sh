#!/usr/bin/env bash
set -uo pipefail

ROOT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
BIN="${1:-}"

if [[ -z "$BIN" ]]; then
    printf 'usage: %s <cipher_tool-binary>\n' "$0" >&2
    exit 2
fi

if [[ "$BIN" != /* ]]; then
    BIN="$ROOT_DIR/$BIN"
fi

if [[ ! -x "$BIN" ]]; then
    printf 'ERROR: executable not found: %s\n' "$BIN" >&2
    exit 2
fi

PASS=0
FAIL=0

run_case() {
    local name="$1"
    local expected_exit="$2"
    local expected_text="$3"
    shift 3

    local output actual_exit
    if output=$("$BIN" "$@" 2>&1); then
        actual_exit=0
    else
        actual_exit=$?
    fi

    local ok=1
    if [[ "$actual_exit" -ne "$expected_exit" ]]; then
        printf 'FAIL [%s] exit=%s expected=%s\n' "$name" "$actual_exit" "$expected_exit"
        ok=0
    fi

    if [[ -n "$expected_text" ]] && ! grep -Fq -- "$expected_text" <<< "$output"; then
        printf 'FAIL [%s] missing output: %s\n' "$name" "$expected_text"
        ok=0
    fi

    if [[ "$ok" -eq 1 ]]; then
        printf 'PASS [%s]\n' "$name"
        PASS=$((PASS + 1))
    else
        printf '  actual output:\n'
        while IFS= read -r line; do
            printf '    %s\n' "$line"
        done <<< "$output"
        FAIL=$((FAIL + 1))
    fi
}

run_case 'help'                         0 'Usage:' --help
run_case 'short help'                   0 'Usage:' -h
run_case 'valid key'                    0 'VALID' validate 15
run_case 'negative key normalization'   0 'a          : 15' validate -11
run_case 'invalid key'                  2 'INVALID' validate 6
run_case 'encrypt'                      0 'hasil      : HUZSO' encrypt VIRUS 15 4
run_case 'encrypt lowercase and digits' 0 'hasil      : HUZSO-42' encrypt Virus-42 15 4
run_case 'decrypt'                      0 'hasil      : VIRUS' decrypt HUZSO 15 4
run_case 'invalid encryption key'       2 'ERROR: kunci' encrypt VIRUS 6 4
run_case 'missing command'              1 'no command given'
run_case 'unknown command'              1 'unknown command: encode' encode VIRUS
run_case 'invalid integer'              1 'invalid integer' validate abc
run_case 'integer overflow'             1 'invalid integer' validate 2147483648

printf '\nResult: %s passed, %s failed\n' "$PASS" "$FAIL"
[[ "$FAIL" -eq 0 ]]
