#!/usr/bin/env python3
"""The timing rules must name clocks that exist and keep related clocks related.

A misspelt clock name is only a warning in Quartus: the rule is dropped and the
build goes on, which is how the memory interface went unconstrained since 2023.
"""
import re
import unittest
from pathlib import Path

FPGA = Path(__file__).resolve().parent.parent / "src" / "fpga"
SDC = re.sub(r"(?m)^\s*#.*$", "", (FPGA / "core/core_constraints.sdc").read_text()).replace("\\\n", " ")
PLL = re.compile(r"ic\|pll\|pll_inst\|altera_pll_i\|(\w+)\[(\d+)\]\.gpll~PLL_OUTPUT_COUNTER\|divclk")


class TimingConstraints(unittest.TestCase):
    def test_clock_names_exist(self):
        names = PLL.findall(SDC)
        self.assertTrue(names)
        # Fitted designs call every output of this PLL general[N].
        self.assertEqual({kind for kind, _ in names}, {"general"})
        top = (FPGA / "core/core_top.v").read_text()
        used = set(re.findall(r"(?m)^\s*\.outclk_(\d)\s*\(", top))
        self.assertLessEqual({n for _, n in names}, used)

    def test_memory_and_system_clocks_are_timed_together(self):
        cut = re.search(r"set_clock_groups[^\n]*", SDC).group()
        groups = [set(n for _, n in PLL.findall(g)) for g in cut.split("-group")[1:]]
        self.assertTrue(any({"0", "1", "3"} <= g for g in groups), groups)

    def test_memory_pins_are_constrained(self):
        for ports in ("dram_dq", "dram_dqm", "dram_a", "dram_ba", "dram_cas_n", "dram_ras_n", "dram_we_n"):
            self.assertRegex(SDC, r"set_output_delay[^\n]*\b" + ports + r"\b")
        self.assertRegex(SDC, r"set_input_delay[^\n]*\bdram_dq\b")

    def test_memory_clock_follows_its_register(self):
        self.assertRegex(SDC, r"create_generated_clock[^\n]*get_registers \{[^}]*\|sd_clk\}\]")

    def test_memory_pins_use_their_own_registers(self):
        qsf = (FPGA / "ap_core.qsf").read_text()
        for name, pin in (("FAST_INPUT_REGISTER", "dram_dq[*]"), ("FAST_OUTPUT_ENABLE_REGISTER", "dram_dq[*]"), ("FAST_OUTPUT_REGISTER", "dram_clk")):
            self.assertIn(f"-name {name} ON -to {pin}", qsf)
        # The address has time to spare at the pin and none before the register.
        for pin in ("dram_a[*]", "dram_ba[*]"):
            self.assertNotIn(f"-name FAST_OUTPUT_REGISTER ON -to {pin}", qsf)

    def test_registers_facing_the_cpu_stay_put(self):
        # Retiming moved the hit logic behind these, into the CPU's path.
        for file, reg in (("cpu_cache_new.v", "rd_iram0"), ("cpu_cache_new.v", "cpu_ack"), ("sdram_ctrl.v", "write_ena")):
            text = (FPGA / "core/amiga" / file).read_text(errors="replace")
            self.assertRegex(text, r"\(\* dont_retime \*\)[^\n;,]*\b" + reg + r"\b")

    def test_no_logic_analyser_in_the_build(self):
        qsf = (FPGA / "ap_core.qsf").read_text()
        self.assertNotIn("ENABLE_SIGNALTAP ON", qsf)
        self.assertNotIn("auto_signaltap", qsf)

    def test_rules_are_read_once(self):
        qsf = (FPGA / "ap_core.qsf").read_text()
        self.assertIn('read_sdc "core/core_constraints.sdc"', (FPGA / "apf/apf_constraints.sdc").read_text())
        self.assertNotIn("SDC_FILE core/core_constraints.sdc", qsf)


if __name__ == "__main__":
    unittest.main()
