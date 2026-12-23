#
# user core constraints (read by apf/apf_constraints.sdc, after derive_pll_clocks)
#
# A name that matches nothing is only a warning in Quartus and the rule is
# dropped. tests/test_timing_constraints.py checks the names here and
# timing_report.tcl fails the build on a dropped rule.
#
# PLL outputs: [0] 113.5 MHz memory, [1] 28.4 MHz system and pixel clock
# (output 2 is identical and merged into it), [3] pixel clock shifted 90 degrees.

# The memory chip's clock is a register that toggles every memory clock, then the pin.
create_generated_clock -name dram_clk_reg -divide_by 2 \
 -source [get_pins {ic|pll|pll_inst|altera_pll_i|general[0].gpll~PLL_OUTPUT_COUNTER|divclk}] \
 [get_registers {core_top:ic|sdram_ctrl:ram1|sd_clk}]
create_generated_clock -name dram_clk_pin \
 -source [get_registers {core_top:ic|sdram_ctrl:ram1|sd_clk}] [get_ports {dram_clk}]

# The PLL outputs share one source and exchange data directly, so they must
# stay in one group. The Pocket bus and the MPU (clk_74a) run independently.
set_clock_groups -asynchronous \
 -group { bridge_spiclk } \
 -group { clk_74a } \
 -group { clk_74b } \
 -group { ic|pll|pll_inst|altera_pll_i|general[0].gpll~PLL_OUTPUT_COUNTER|divclk ic|pll|pll_inst|altera_pll_i|general[1].gpll~PLL_OUTPUT_COUNTER|divclk ic|pll|pll_inst|altera_pll_i|general[3].gpll~PLL_OUTPUT_COUNTER|divclk dram_clk_reg dram_clk_pin }

# System clock to memory controller: two memory clocks.
# - minimig: sdram_ctrl sees the c1 edge one clock after it, and takes the
#   address, data and strobes in state 0, one clock later still.
# - cck: the same slot timing; it selects the chip bus owner on that path.
# - CPU: ram_cs is held off for the first clock (cyc) and is registered, so the
#   cache and write buffer look at the CPU's address and data from the second.
# - CPU to ram_request: the request is checked again when it is used
#   (ram_request.v), so one read too early does no harm.
# Same rules as Minimig-AGA_MiSTer.
set_multicycle_path -setup 2 -from [get_registers {*|minimig:minimig|*}] -to [get_registers {*|sdram_ctrl:ram1|*}]
set_multicycle_path -hold  1 -from [get_registers {*|minimig:minimig|*}] -to [get_registers {*|sdram_ctrl:ram1|*}]
set_multicycle_path -setup 2 -from [get_registers {*|amiga_clk:amiga_clk|cck}] -to [get_registers {*|sdram_ctrl:ram1|*}]
set_multicycle_path -hold  1 -from [get_registers {*|amiga_clk:amiga_clk|cck}] -to [get_registers {*|sdram_ctrl:ram1|*}]
set_multicycle_path -setup 2 -from [get_registers {*|cpu_wrapper:cpu_wrapper|*:cpu_inst_*|*}] -to [get_registers {*|sdram_ctrl:ram1|*}]
set_multicycle_path -hold  1 -from [get_registers {*|cpu_wrapper:cpu_wrapper|*:cpu_inst_*|*}] -to [get_registers {*|sdram_ctrl:ram1|*}]
set_multicycle_path -setup 2 -from [get_registers {*|cpu_wrapper:cpu_wrapper|*:cpu_inst_*|*}] -to [get_registers {*|ram_request:ram_request|cs_q}]
set_multicycle_path -hold  1 -from [get_registers {*|cpu_wrapper:cpu_wrapper|*:cpu_inst_*|*}] -to [get_registers {*|ram_request:ram_request|cs_q}]

# Memory chip. Outputs
# change with its falling edge, one memory clock before the chip samples them.
# Read data is taken with the next rising edge, two memory clocks later.
set_input_delay -clock dram_clk_pin -max 5.9 [get_ports {dram_dq[*]}]
set_input_delay -clock dram_clk_pin -min 0.9 [get_ports {dram_dq[*]}]
set_output_delay -clock dram_clk_pin -max 2.0 [get_ports {dram_a[*] dram_ba[*] dram_dqm[*] dram_dq[*] dram_cas_n dram_ras_n dram_we_n}]
set_output_delay -clock dram_clk_pin -min -1.0 [get_ports {dram_a[*] dram_ba[*] dram_dqm[*] dram_dq[*] dram_cas_n dram_ras_n dram_we_n}]
set_multicycle_path -setup -end 2 -from [get_clocks {dram_clk_pin}] -to [get_registers {*|sdram_ctrl:ram1|*}]
set_multicycle_path -hold  -end 1 -from [get_clocks {dram_clk_pin}] -to [get_registers {*|sdram_ctrl:ram1|*}]
set_multicycle_path -hold -start 1 -from [get_registers {*|sdram_ctrl:ram1|*}] -to [get_clocks {dram_clk_pin}]
