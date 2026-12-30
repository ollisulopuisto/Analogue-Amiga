#!/usr/bin/env bash
# Compiles and runs every host-side test in tests/, in parallel.
set -u
cd "$(dirname "$0")/.."
work="$(mktemp -d "${TMPDIR:-/tmp}/amiga_tests.XXXXXX")"
for source in tests/test_*.cpp; do
    name="$(basename "$source" .cpp)"
    case "$name" in
        test_ide_read_ahead|test_ide_write_batch) include="-Itests/firmware_support/ide -Isrc/MPUBIOS/drivers/HDD" ;;
        *) include="-Itests/firmware_support -Isrc/MPUBIOS/drivers/KMIO -Isrc/MPUBIOS/app" ;;
    esac
    (
        # shellcheck disable=SC2086
        "${CXX:-g++}" -std=c++14 -w $include "$source" -o "$work/$name" > "$work/$name.log" 2>&1 &&
            "$work/$name" >> "$work/$name.log" 2>&1
        echo $? > "$work/$name.exit"
    ) &
done
wait
failures=0
for result in "$work"/*.exit; do
    name="$(basename "$result" .exit)"
    if [ "$(cat "$result")" = 0 ]; then echo "PASS $name"; else echo "FAIL $name"; cat "$work/$name.log"; failures=$((failures + 1)); fi
done
for test in test_reverse_bits test_pocket_package test_timing_constraints test_check_timing test_build_instances; do
    python3 "tests/$test.py" || failures=$((failures + 1))
done
if iverilog -g2005 -o "$work/ram_request" tests/rtl/ram_request_tb.v src/fpga/core/amiga/ram_request.v &&
    vvp -n "$work/ram_request" | tee "$work/ram_request.log" && grep -q "ram_request: PASS" "$work/ram_request.log"; then :; else
    echo "FAIL ram_request"; failures=$((failures + 1))
fi
[ "$failures" -eq 0 ]
