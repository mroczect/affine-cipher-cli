#!/usr/bin/env bash
set -uo pipefail

BIN="${1:-}"
if [[ -z "$BIN" ]]; then
    printf 'usage: %s <galonku_flow-binary>\n' "$0" >&2
    exit 2
fi

if [[ "$BIN" != /* ]]; then
    BIN="$PWD/$BIN"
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

run_case 'full flow order 42'          0 'admin   result    VALID' 42
run_case 'full flow order 43'          0 'admin   result    VALID' 43
run_case 'verify valid token'          0 'admin   result    VALID' --verify GZX42
run_case 'verify tampered token'       3 'admin   result    INVALID' --verify HZX42
run_case 'verify garbage token'        3 'admin   result    INVALID' --verify XXXXX
run_case 'verify missing order'        3 'admin   result    INVALID' --verify GZX99
run_case 'agent unknown order'         1 'agent   result    ERROR' 999
run_case 'no arguments'                1 'usage:'
run_case 'help'                        0 'usage:' --help
run_case 'invalid order ID'            1 'must be an integer' abc
run_case 'negative order ID'           1 'must be positive' -5
run_case 'integer overflow'            1 'must be an integer' 2147483648
run_case 'trailing characters'         1 'must be an integer' 42x
run_case 'verify missing token'        1 'needs exactly one' --verify
run_case 'verify extra argument'       1 'needs exactly one' --verify GZX42 extra

# A token is data, not shell syntax. This also checks the popen() quoting path.
scratch="$(mktemp -d)"
marker="$scratch/command-was-executed"
malicious_token="\$(touch '$marker')"
run_case 'shell metacharacters stay data' 3 'admin   result    INVALID' --verify "$malicious_token"
if [[ -e "$marker" ]]; then
    printf 'FAIL [shell injection guard] token executed a shell command\n'
    FAIL=$((FAIL + 1))
else
    printf 'PASS [shell injection guard]\n'
    PASS=$((PASS + 1))
fi
rm -rf "$scratch"

printf '\nResult: %s passed, %s failed\n' "$PASS" "$FAIL"
[[ "$FAIL" -eq 0 ]]
