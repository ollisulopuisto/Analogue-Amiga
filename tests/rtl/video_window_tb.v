// The picture window of Analogue_video_encoder.v as the Pocket's scaler sees it: every frame has exactly
// the size of the scaler slot it names (dist/.../video.json), one SKIP per two clocks, and the picture is
// centred on the Amiga's display window once that has stood still for a while.
`timescale 1ns/1ps
module synch_3 #(parameter WIDTH = 1) (input [WIDTH-1:0] i, output reg [WIDTH-1:0] o, input clk);
	reg [WIDTH-1:0] a, b;
	always @(posedge clk) {o, b, a} <= {b, a, i};
endmodule

module tb;
	parameter PART = 0;
	reg clk = 0; always #5 clk = ~clk;
	reg pal = 1; reg [8:0] lines = 312;
	reg [10:0] x = 0; reg [8:0] y = 0;            // 1816 clocks a line, 1508 of them outside blanking
	reg [10:0] dx = 100, dw = 1280; reg [8:0] dy = 44, dh = 256;
	reg bw = 0; reg [31:0] ba = 0, bd = 0;
	wire hbl = x < 308;
	wire in_y = y >= dy && y < dy + dh;
	wire diw_h = !hbl && x >= 308 + dx && x < 308 + dx + dw;
	wire [23:0] rgb; wire de, skip, vs_o, hs_o;
	Analogue_video_encoder #(.AUTO_STABLE(5'd3)) dut (.clk_74a(clk), .bridge_wr(bw), .bridge_rd(1'b0), .bridge_addr(ba), .bridge_wr_data(bd),
		.video_rgb_clock(clk), .hs(!(x >= 20 && x < 150)), .vs(!(y < 3)), .r(8'h55), .g(8'h55), .b(8'h55),
		.lace(1'b0), .field1(1'b0), .res({pal, 1'b0}), .hblank_i(hbl), .vblank_i(y < 20),
		.clk7n_en(1'b0), .clk7_en(1'b0), .ce_pix(1'b1), .diw_h(diw_h), .diw_v(in_y), .diw_dma(in_y && x[3] && x > 400),
		.LED(1'b0), .light_enable(1'b1), .ide_c_led(1'b0), .ide_f_led(1'b0),
		.video_rgb_reg(rgb), .video_de_reg(de), .video_vs_i_reg(vs_o), .video_hs_i_reg(hs_o), .video_skip(skip));

	function [9:0] sw(input [2:0] s); case (s) 0: sw = 704; 1: sw = 568; 2, 3: sw = 704; 4, 5: sw = 640; 6: sw = 544; default: sw = 512; endcase endfunction
	function [8:0] sh(input [2:0] s); case (s) 0: sh = 240; 1: sh = 220; 2, 3: sh = 288; 4, 5, 6: sh = 256; default: sh = 240; endcase endfunction

	integer clks = 0, skips = 0, rows = 0, badlen = 0, first_x = 0, first_y = 0, bad = 0, checked = 0;
	reg de1 = 0; reg [2:0] slot = 0;
	integer r_rows, r_bad, r_x, r_y, r_skipbad, skipbad = 0; reg [2:0] r_slot;
	always @(posedge clk) begin
		x <= x == 1815 ? 0 : x + 1;
		if (x == 1815) y <= y == lines - 1 ? 0 : y + 1;
		de1 <= de;
		if (skip) skips = skips + 1;
		if (de) begin
			if (!de1 && rows == 0) begin first_x = x; first_y = y; end
			clks = clks + 1;
		end
		if (!de && de1) begin
			slot = rgb[15:13]; rows = rows + 1;
			if (clks != 2 * sw(slot)) badlen = badlen + 1;
			clks = 0;
		end
		if (x == 200 && y == 1) begin                 // a frame is over (SKIP runs a few clocks behind DE)
			if (skips != rows * sw(slot)) skipbad = skipbad + 1;
			r_rows = rows; r_bad = badlen; r_x = first_x; r_y = first_y; r_slot = slot; r_skipbad = skipbad;
			rows = 0; badlen = 0; skips = 0; skipbad = 0;
		end
	end
	task frames(input integer n); repeat (n) begin @(posedge clk); while (!(x == 210 && y == 1)) @(posedge clk); end endtask
	task menu(input [7:0] a, input [31:0] d); begin @(posedge clk); ba <= {24'hA00000, a}; bd <= d; bw <= 1; @(posedge clk); bw <= 0; end endtask
	integer cx, cy, held;
	task check(input [2:0] want);
		begin
			checked = checked + 1;
			if (r_slot !== want || r_rows != sh(want) || r_bad != 0 || r_skipbad != 0) begin bad = bad + 1; $display("bad: slot %0d want %0d, %0d rows, %0d rows of a wrong length, SKIP %0d", r_slot, want, r_rows, r_bad, r_skipbad); end
			// twice the distance between the centres; the window may be held back by the edges of the frame
			cx = (2 * r_x + 2 * sw(want)) - (2 * (308 + dx) + dw); cy = (2 * r_y + sh(want)) - (2 * dy + dh);
			if ((cx > 24 || cx < -24) && r_x > 330 && r_x + 2 * sw(want) < 1780) begin bad = bad + 1; $display("bad: slot %0d off centre by %0d clocks", want, cx / 2); end
			if ((cy > 6 || cy < -6) && r_y > 7 && r_y + sh(want) < (pal ? 306 : 256)) begin bad = bad + 1; $display("bad: slot %0d off centre by %0d lines", want, cy / 2); end
			$display("  slot %0d: %0d x %0d, off centre %0d clocks %0d lines", r_slot, sw(r_slot), r_rows, cx / 2, cy / 2);
		end
	endtask
	// PART 0 and 1 cover PAL, 2 NTSC; run_host_tests.sh runs them side by side
	initial begin
		if (PART == 0) begin
			frames(9); check(2);
			menu(8'h0C, 1); frames(3); check(3);
			menu(8'h10, 1); frames(3); check(5);
			menu(8'h0C, 0); frames(3); check(4);
		end else if (PART == 1) begin
			menu(8'h10, 2); frames(9); check(6);
			menu(8'h10, 3); frames(3); check(7);
			held = r_x; dx = 160; dy = 36; dw = 1024; dh = 240;   // another screen: not at once ...
			frames(3); if (r_x != held) begin bad = bad + 1; $display("bad: the picture moved at once"); end
			frames(6); check(7);                                   // ... but once it has stood still
			if (r_x == held) begin bad = bad + 1; $display("bad: the picture never moved"); end
		end else begin
			pal = 0; lines = 262; dh = 200; menu(8'h10, 1); frames(10); check(1);
			menu(8'h10, 0); frames(3); check(0);
		end
		$display("video_window %0d: %0s, %0d checks", PART, bad == 0 ? "PASS" : "FAIL", checked); $finish;
	end
endmodule
