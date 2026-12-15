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
        echo "FAIL [$name]: exit $exit_code, expected $expected_exit"
        ok=0
    fi
    if [[ -n "$expected_substr" ]] && ! grep -qF -- "$expected_substr" <<< "$output"; then
        echo "FAIL [$name]: missing: $expected_substr"
        echo "  got: $output"
        ok=0
    fi

    if [[ "$ok" -eq 1 ]]; then
        echo "PASS [$name]"
        PASS=$((PASS + 1))
    else
        FAIL=$((FAIL + 1))
    fi
}

roundtrip() {
    local name="$1"
    local text="$2"
    local a="$3"
    local b="$4"

    local enc dec
    enc=$("$BIN" encrypt "$text" "$a" "$b" | awk -F'hasil      : ' 'NF>1 {print $2}')
    dec=$("$BIN" decrypt "$enc" "$a" "$b" | awk -F'hasil      : ' 'NF>1 {print $2}')

    if [[ "$dec" == "$text" ]]; then
        echo "PASS [$name]"
        PASS=$((PASS + 1))
    else
        echo "FAIL [$name]: roundtrip ($text -> $enc -> $dec)"
        FAIL=$((FAIL + 1))
    fi
}

run_case "encrypt VIRUS a=15 b=4"     0 "HUZSO"   encrypt VIRUS 15 4
run_case "encrypt HELLO a=7 b=3"      0 "AFCCX"   encrypt HELLO 7 3
run_case "decrypt HUZSO a=15 b=4"     0 "VIRUS"   decrypt HUZSO 15 4
run_case "decrypt AFCCX a=7 b=3"      0 "HELLO"   decrypt AFCCX 7 3
run_case "validate 15"                0 "VALID"   validate 15
run_case "validate 7"                 0 "VALID"   validate 7
run_case "validate 6"                 2 "INVALID" validate 6
run_case "validate 13"                2 "INVALID" validate 13
run_case "encrypt invalid a"          2 ""        encrypt VIRUS 6 4
run_case "unknown command"            1 ""        foo
run_case "validate invalid int"       1 ""        validate abc
run_case "encrypt missing args"       1 ""        encrypt VIRUS
run_case "no args"                    1 ""

roundtrip "roundtrip VIRUS"    "VIRUS"   15 4
roundtrip "roundtrip HELLO"    "HELLO"   7 3
roundtrip "roundtrip ORD42"    "ORD42"   15 4
roundtrip "roundtrip GALONKU"  "GALONKU" 25 2

echo
echo "Summary: $PASS passed, $FAIL failed"
[[ $FAIL -eq 0 ]]
