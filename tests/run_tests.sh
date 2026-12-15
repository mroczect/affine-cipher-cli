#!/usr/bin/env bash
set -u

BIN="${1:?usage: $0 <binary>}"
PASS=0
FAIL=0

run_case() {
    local name="$1"
    local expected_exit="$2"
    local expected_substr="$3"
    shift 3

    local output exit_code
    output=$("$BIN" "$@" 2>&1)
    exit_code=$?

    local ok=1
    if [[ "$exit_code" -ne "$expected_exit" ]]; then
        echo "FAIL [$name] exit=$exit_code expected=$expected_exit"
        ok=0
    fi
    if [[ -n "$expected_substr" ]] && ! grep -qF -- "$expected_substr" <<< "$output"; then
        echo "FAIL [$name] missing: $expected_substr"
        ok=0
    fi

    if [[ "$ok" -eq 1 ]]; then
        echo "PASS [$name]"
        PASS=$((PASS + 1))
    else
        echo "  output was:"
        while IFS= read -r line; do
            echo "    $line"
        done <<< "$output"
        FAIL=$((FAIL + 1))
    fi
}

# Expected tokens for orders in orders.txt (a=15, b=4):
#   order 42 -> ORD42 -> GZX42
#   order 43 -> ORD43 -> GZX43
#   order 44 -> ORD44 -> GZX44
#   order 45 -> ORD45 -> GZX45
# HZX42 decrypts to VRD42 (prefix bad)
# GZX99 decrypts to ORD99 (order missing)

run_case "full flow order 42"         0  "admin   result    VALID"    42
run_case "full flow order 43"         0  "admin   result    VALID"    43
run_case "verify valid token"         0  "admin   result    VALID"    --verify GZX42
run_case "verify tampered token"      3  "admin   result    INVALID"  --verify HZX42
run_case "verify garbage token"       3  "admin   result    INVALID"  --verify XXXXX
run_case "verify non-existent order"  3  "admin   result    INVALID"  --verify GZX99
run_case "agent unknown order"        1  "agent   result    ERROR"    999

run_case "no args"                    1  "usage:"
run_case "help"                       0  "usage:"              --help
run_case "invalid id"                 1  "must be an integer"  abc
run_case "negative id"                1  "must be positive"    -5
run_case "verify missing token"       1  "needs <token>"       --verify

echo
echo "Result: $PASS passed, $FAIL failed"
[[ $FAIL -eq 0 ]]
