// The CPU's memory request may still be settling one memory clock after the CPU moved on. A request that
// was read wrong then must not reach the memory controller, and a right one must not come later than before.
`timescale 1ns/1ps
module ram_request_tb;
	reg clk = 0, ready = 0, cyc = 0, cpu_type = 1, sel = 0;
	wire cs;
	integer errors = 0;
	ram_request dut (.clk(clk), .ready(ready), .cyc(cyc), .cpu_type(cpu_type), .sel(sel), .cs(cs));
	always #5 clk = ~clk;
	task expect_cs(input want, input [8*40:1] what); begin
		if (cs !== want) begin errors = errors + 1; $display("FAIL: %0s: cs=%b, expected %b", what, cs, want); end
	end endtask
	// The value the memory controller samples is the one just before the clock edge.
	initial begin
		@(posedge clk); #1 sel = 1;                       // unsettled: reads as a request
		@(posedge clk); #1 sel = 0;                       // settled: not a memory address
		#8 expect_cs(0, "false request");
		repeat (2) @(posedge clk);
		#1 sel = 1;
		@(posedge clk); #9 expect_cs(1, "real request, one clock later");
		ready = 1; cyc = 1;
		@(posedge clk); #1 cyc = 0; #8 expect_cs(0, "68020: held off as the CPU moves on");
		@(posedge clk); #9 expect_cs(1, "68020: next request");
		cpu_type = 0; cyc = 1;
		@(posedge clk); #9 expect_cs(1, "68000: not held off");
		if (errors) $display("FAILED"); else $display("ram_request: PASS");
		$finish;
	end
endmodule
