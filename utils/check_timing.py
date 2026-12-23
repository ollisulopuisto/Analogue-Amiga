#!/usr/bin/env python3
"""Fail on a dropped timing rule; warn about paths that miss timing.

Usage: check_timing.py timing.log ap_core.sta.summary
"""
import re
import sys
from pathlib import Path

DROPPED = re.compile(r"(?:Warning|Error) \(\d+\): (?:Ignored |Assignment ).*core_constraints\.sdc.*")
RESULT = re.compile(r"Type\s*:.*Model (Setup|Hold|Recovery|Removal) '([^']+)'\s*\nSlack\s*:\s*(-?[\d.]+)")


def dropped_rules(log):
    return sorted(set(DROPPED.findall(log)))


def worst(summary):
    found = {}
    for check, clock, slack in RESULT.findall(summary):
        found[check, clock] = min(float(slack), found.get((check, clock), float("inf")))
    return found


def main(argv):
    dropped = dropped_rules(Path(argv[1]).read_text(errors="replace"))
    results = worst(Path(argv[2]).read_text(errors="replace"))
    for (check, clock), slack in sorted(results.items(), key=lambda item: item[1]):
        print(f"{'::warning::misses timing: ' if slack < 0 else ''}{check} {slack:+.3f} ns {clock}")
    for line in dropped:
        print(f"::error::{line}")
    if not results:
        print("::error::no timing results found")
    return 1 if dropped or not results else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
