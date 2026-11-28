// tb/gesummv_tb.sv: testbench for a Bambu gesummv point (out = alpha A x + beta B x, W lanes a beat: EI bits a lane in; out one EO-bit element a row).
// From dslx-exercises' tb/gesummv_tb.sv (tb/SOURCE), with bambu_ctl (tb/bambu.svh) in place
// of the cfg channel; the run-time pins are constants held for the whole run.
// Compile-time defines (bench/bambu.py sets them): DUT (the top module, Bambu's mangled C++ name), W, EI, EO, N (the size's elements), NOUT (out's elements, N), LOOP_COUNT (beats per task, N * N / W), LEN (beats a row, N / W), ALPHA and BETA (from IN_alpha.hex and IN_beta.hex), STALL (0: cycle run, 1: stall run), MAXCYC (watchdog).
// The vector files IN_A.hex, IN_B.hex, IN_x.hex and EXP_out.hex are in the simulation folder. The streams follow recipes/gesummv/gesummv_v3.json's order (kernels/a/gesummv/gesummv.x): x again for every row (str_src in common.svh).
// Prints one line: PASS|FAIL gesummv N=.. W=.. stall=.. cycles=.. cycles_done=.. latency=..
//   cycles:      last result minus the start pulse
//   cycles_done: done_port minus the start pulse
//   latency:     first result minus first input beat
`include "bambu.svh"

`ifndef W
`define W 4
`endif
`ifndef EI
`define EI 8
`endif
`ifndef EO
`define EO 32
`endif
`ifndef N
`define N 256
`endif
`ifndef NOUT
`define NOUT 16
`endif
`ifndef LOOP_COUNT
`define LOOP_COUNT (`N / `W)
`endif
`ifndef ALPHA
`define ALPHA 3
`endif
`ifndef BETA
`define BETA 2
`endif
`ifndef LEN
`define LEN (`NOUT / `W)
`endif
`ifndef STALL
`define STALL 0
`endif
`ifndef MAXCYC
`define MAXCYC 100000
`endif

module tb;
  localparam int W = `W;
  localparam int EI = `EI;
  localparam int EO = `EO;
  localparam int N = `N;
  localparam int NA = `LOOP_COUNT * W;  // elements of A and of B
  localparam int KB = `LEN;     // beats a row
  localparam int NC = KB * W;   // rows and columns of A and B, out's length
  localparam int STALL = `STALL;
  localparam int TASKS = STALL ? 2 : 1;

  logic clk = 1'b0, rst = 1'b1;
  always #5 clk = ~clk;  // 10 ns
  int cycle = 0;
  always @(posedge clk) cycle <= cycle + 1;

  logic start, done;
  logic [EI*W-1:0] a_d, b_d, x_d;
  logic [EO-1:0] r_d;
  logic a_v, a_r, b_v, b_r, x_v, x_r, r_v, r_r;
  int st_n, dn_n, st_t0, dn_t0, a_n, a_t0, b_n, b_t0, x_n, x_t0, r_n, r_bad, r_t0, r_t1;

  bambu_ctl #(.TASKS(TASKS)) u_ctl (
      .clk(clk), .rst(rst), .cycle(cycle), .start(start), .done(done),
      .started(st_n), .finished(dn_n), .t_first(st_t0), .t_done_first(dn_t0));
  beat_src #(.W(W), .EW(EI), .NELEM(NA), .FILE("IN_A.hex"), .TASKS(TASKS), .STALL(STALL), .SEED(11)) u_a (
      .clk(clk), .rst(rst), .cycle(cycle), .data(a_d), .valid(a_v), .ready(a_r), .sent(a_n), .t_first(a_t0));
  beat_src #(.W(W), .EW(EI), .NELEM(NA), .FILE("IN_B.hex"), .TASKS(TASKS), .STALL(STALL), .SEED(17)) u_b (
      .clk(clk), .rst(rst), .cycle(cycle), .data(b_d), .valid(b_v), .ready(b_r), .sent(b_n), .t_first(b_t0));
  str_src #(.W(W), .EW(EI), .NELEM(NC), .NBEATS(`LOOP_COUNT), .BI(KB), .SO(0), .SI(W), .SL(1),
            .FILE("IN_x.hex"), .TASKS(TASKS), .STALL(STALL), .SEED(23)) u_x (
      .clk(clk), .rst(rst), .cycle(cycle), .data(x_d), .valid(x_v), .ready(x_r), .sent(x_n), .t_first(x_t0));
  beat_chk #(.W(1), .EW(EO), .NELEM(NC), .FILE("EXP_out.hex"), .NAME("out"), .STALL(STALL), .SEED(37)) u_r (
      .clk(clk), .rst(rst), .cycle(cycle), .data(r_d), .valid(r_v), .ready(r_r),
      .got(r_n), .bad(r_bad), .t_first(r_t0), .t_last(r_t1));

  `DUT dut (
      .clock(clk), .reset(~rst), .start_port(start), .done_port(done),
      .loop_count(32'(`LOOP_COUNT)), .len(32'(`LEN)), .alpha(EO'(`ALPHA)), .beta(EO'(`BETA)),
      .A_TDATA(a_d), .A_TVALID(a_v), .A_TREADY(a_r),
      .B_TDATA(b_d), .B_TVALID(b_v), .B_TREADY(b_r),
      .x_TDATA(x_d), .x_TVALID(x_v), .x_TREADY(x_r),
      .out_TDATA(r_d), .out_TVALID(r_v), .out_TREADY(r_r));

  initial begin
    repeat (3) @(posedge clk);
    rst <= 1'b0;
    fork
      wait (r_n == TASKS * NC && dn_n == TASKS);
      begin
        repeat (`MAXCYC) @(posedge clk);
        $display("FAIL gesummv N=%0d W=%0d stall=%0d timeout after %0d cycles: %0d of %0d results out, %0d of %0d done",
                 NA, W, STALL, `MAXCYC, r_n, TASKS * NC, dn_n, TASKS);
        $finish;
      end
    join_any
    @(posedge clk);
    $display("%0s gesummv N=%0d W=%0d stall=%0d cycles=%0d cycles_done=%0d latency=%0d: %0d of %0d results differ",
             r_bad ? "FAIL" : "PASS", NA, W, STALL, r_t1 - st_t0, dn_t0 - st_t0, r_t0 - a_t0, r_bad, TASKS * NC);
    $finish;
  end
endmodule
