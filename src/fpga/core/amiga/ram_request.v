// The CPU's request to the memory controller, in the memory clock's domain.
module ram_request
(
	input  clk,       // memory clock, four to a system clock
	input  ready,     // the memory answered
	input  cyc,       // the clock before the CPU moves on
	input  cpu_type,  // 68020
	input  sel,       // the CPU's address is in memory: settled two clocks after the CPU moved
	output cs
);

reg cs_q = 0;
always @(posedge clk) cs_q <= ~(ready & cyc & cpu_type) & sel;

// cs_q may have read sel one clock too early, while it was settling. A request
// read wrong ends here: sel is right by the time the controller looks at cs. One
// missed is read again on the next clock.
assign cs = cs_q & sel;

endmodule
