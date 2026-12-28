//
// Copyright (C) 2026  manfredi90
//
// This file is part of Open Source Scan Converter project.
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <http://www.gnu.org/licenses/>.
//

// Fine trim of FPGA PLL output clock via dynamic phase steps (1/8 VCO period
// each) spread evenly in time:
//   steps per clk = (ff + 4*err) / 65536,  positive = faster output
// ff: offset calculated by CPU from the source frame period
// err: lag of the output at last input frame start (output clocks). Quasi-static,
//      a value sampled while changing affects at most one step.
// Steps are at least 5 clocks apart with |ff| <= 9800 and |err| <= 511.
module pll_trim (
    input clk,                      // = scanclk of the PLL
    input en,
    input signed [14:0] ff,
    input signed [9:0] err,
    output reg phasestep,
    output reg phaseupdown          // 1 = up: output edges later (slower)
);

reg signed [14:0] rate = 15'sd0;
reg [15:0] acc = 16'h0;
reg [2:0] ctr = 3'h0;
wire [16:0] sum = {1'b0, acc} + {1'b0, rate[14], rate};
wire step = sum[16] ^ rate[14];     // carry (positive rate) / borrow (negative)

initial phasestep = 1'b0;
initial phaseupdown = 1'b0;

always @(posedge clk) begin
    rate <= en ? (ff + $signed({{3{err[9]}}, err, 2'b00})) : 15'sd0;
    acc <= sum[15:0];
    if (ctr != 3'h0) begin
        ctr <= ctr - 1'b1;
        phasestep <= (ctr > 3'h2);
    end else if (step) begin
        ctr <= 3'h4;
        phasestep <= 1'b1;
        phaseupdown <= rate[14];
    end
end

endmodule
