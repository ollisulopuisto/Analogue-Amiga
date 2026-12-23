#!/usr/bin/env python3
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "utils"))
import check_timing  # noqa: E402

LOG = """Info (332104): Reading SDC File: 'core/core_constraints.sdc'
Warning (332174): Ignored filter at core_constraints.sdc(8): counter[1] could not be matched with a clock
Warning (332049): Ignored set_input_delay at core_constraints.sdc(22): Argument -clock is not an object ID
Warning (332174): Ignored filter at fx68k.sdc(1): x could not be matched with a keeper
"""
SUMMARY = """Type  : Slow 1100mV 85C Model Setup 'clk_74a'
Slack : 1.500
TNS   : 0.000

Type  : Slow 1100mV 0C Model Setup 'clk_74a'
Slack : -0.250
TNS   : -0.250
"""


class CheckTiming(unittest.TestCase):
    def test_dropped_rules_in_our_file(self):
        self.assertEqual(len(check_timing.dropped_rules(LOG)), 2)

    def test_worst_slack_over_all_models(self):
        self.assertEqual(check_timing.worst(SUMMARY), {("Setup", "clk_74a"): -0.25})


if __name__ == "__main__":
    unittest.main()
