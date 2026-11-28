// tb/mvt_tb.sv: testbench for a Bambu mvt point (x1 += A y1, x2 += A^T y2, W lanes a beat: EI bits a lane in, EO out).
// From dslx-exercises' tb/mvt_tb.sv (tb/SOURCE), with bambu_ctl (tb/bambu.svh) in place
// of the cfg channel; the run-time pins are constants held for the whole run.
// Compile-time defines (bench/bambu.py sets them): DUT (the top module, Bambu's mangled C++ name), W, EI, EO, N (elements of A, M * N), LOOP_COUNT (beats per task, M * N / W), LEN (beats a row, N / W), STALL (0: cycle run, 1: stall run), MAXCYC (watchdog).
// The vector files IN_A.hex, IN_y1.hex, IN_y2.hex, IN_x1.hex, IN_x2.hex, EXP_x1.hex and EXP_x2.hex are in the simulation folder. The streams follow recipes/mvt/mvt_v6.json's order (kernels/a/mvt/mvt.x): y1 again for every row (str_src in common.svh).
// Prints one line: PASS|FAIL mvt N=.. W=.. stall=.. cycles=.. cycles_done=.. latency=..
//   cycles:      the last output beat (x1 or x2) minus the start pulse
//   cycles_done: done_port minus the start pulse
//   latency:     first output beat minus first input beat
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
`ifndef LOOP_COUNT
`define LOOP_COUNT (`N / `W)
`endif
`ifndef LEN
`define LEN 4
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
  localparam int KB = `LEN;                // beats a row
  localparam int M = `LOOP_COUNT / `LEN;   // rows of A
  localparam int NC = KB * W;              // columns of A
  localparam int STALL = `STALL;
  localparam int TASKS = STALL ? 2 : 1;

  logic clk = 1'b0, rst = 1'b1;
  always #5 clk = ~clk;  // 10 ns
  int cycle = 0;
  always @(posedge clk) cycle <= cycle + 1;

  logic start, done;
  logic [EI*W-1:0] a_d, y1_d;
  logic [EI-1:0] y2_d;
  logic [EO-1:0] x1i_d, x1_d;
  logic [EO*W-1:0] x2i_d, x2_d;
  logic a_v, a_r, y1_v, y1_r, y2_v, y2_r, x1i_v, x1i_r, x2i_v, x2i_r, x1_v, x1_r, x2_v, x2_r;
  int st_n, dn_n, st_t0, dn_t0, a_n, a_t0, y1_n, y1_t0, y2_n, y2_t0, x1i_n, x1i_t0, x2i_n, x2i_t0;
  int x1_n, x1_bad, x1_t0, x1_t1, x2_n, x2_bad, x2_t0, x2_t1;

  bambu_ctl #(.TASKS(TASKS)) u_ctl (
      .clk(clk), .rst(rst), .cycle(cycle), .start(start), .done(done),
      .started(st_n), .finished(dn_n), .t_first(st_t0), .t_done_first(dn_t0));
  beat_src #(.W(W), .EW(EI), .NELEM(N), .FILE("IN_A.hex"), .TASKS(TASKS), .STALL(STALL), .SEED(11)) u_a (
      .clk(clk), .rst(rst), .cycle(cycle), .data(a_d), .valid(a_v), .ready(a_r), .sent(a_n), .t_first(a_t0));
  str_src #(.W(W), .EW(EI), .NELEM(NC), .NBEATS(`LOOP_COUNT), .BI(KB), .SO(0), .SI(W), .SL(1),
            .FILE("IN_y1.hex"), .TASKS(TASKS), .STALL(STALL), .SEED(23)) u_y1 (
      .clk(clk), .rst(rst), .cycle(cycle), .data(y1_d), .valid(y1_v), .ready(y1_r), .sent(y1_n), .t_first(y1_t0));
  beat_src #(.W(1), .EW(EI), .NELEM(M), .FILE("IN_y2.hex"), .TASKS(TASKS), .STALL(STALL), .SEED(29)) u_y2 (
      .clk(clk), .rst(rst), .cycle(cycle), .data(y2_d), .valid(y2_v), .ready(y2_r), .sent(y2_n), .t_first(y2_t0));
  beat_src #(.W(1), .EW(EO), .NELEM(M), .FILE("IN_x1.hex"), .TASKS(TASKS), .STALL(STALL), .SEED(31)) u_x1i (
      .clk(clk), .rst(rst), .cycle(cycle), .data(x1i_d), .valid(x1i_v), .ready(x1i_r), .sent(x1i_n), .t_first(x1i_t0));
  beat_src #(.W(W), .EW(EO), .NELEM(NC), .FILE("IN_x2.hex"), .TASKS(TASKS), .STALL(STALL), .SEED(41)) u_x2i (
      .clk(clk), .rst(rst), .cycle(cycle), .data(x2i_d), .valid(x2i_v), .ready(x2i_r), .sent(x2i_n), .t_first(x2i_t0));
  beat_chk #(.W(1), .EW(EO), .NELEM(M), .FILE("EXP_x1.hex"), .NAME("x1"), .STALL(STALL), .SEED(37)) u_x1 (
      .clk(clk), .rst(rst), .cycle(cycle), .data(x1_d), .valid(x1_v), .ready(x1_r),
      .got(x1_n), .bad(x1_bad), .t_first(x1_t0), .t_last(x1_t1));
  beat_chk #(.W(W), .EW(EO), .NELEM(NC), .FILE("EXP_x2.hex"), .NAME("x2"), .STALL(STALL), .SEED(43)) u_x2 (
      .clk(clk), .rst(rst), .cycle(cycle), .data(x2_d), .valid(x2_v), .ready(x2_r),
      .got(x2_n), .bad(x2_bad), .t_first(x2_t0), .t_last(x2_t1));

  `DUT dut (
      .clock(clk), .reset(~rst), .start_port(start), .done_port(done),
      .loop_count(32'(`LOOP_COUNT)), .len(32'(`LEN)),
      .A_TDATA(a_d), .A_TVALID(a_v), .A_TREADY(a_r),
      .y1_TDATA(y1_d), .y1_TVALID(y1_v), .y1_TREADY(y1_r),
      .y2_TDATA(y2_d), .y2_TVALID(y2_v), .y2_TREADY(y2_r),
      .x1_in_TDATA(x1i_d), .x1_in_TVALID(x1i_v), .x1_in_TREADY(x1i_r),
      .x2_in_TDATA(x2i_d), .x2_in_TVALID(x2i_v), .x2_in_TREADY(x2i_r),
      .x1_TDATA(x1_d), .x1_TVALID(x1_v), .x1_TREADY(x1_r),
      .x2_TDATA(x2_d), .x2_TVALID(x2_v), .x2_TREADY(x2_r));

  initial begin
    repeat (3) @(posedge clk);
    rst <= 1'b0;
    fork
      wait (x1_n == TASKS * M && x2_n == TASKS * KB && dn_n == TASKS);
      begin
        repeat (`MAXCYC) @(posedge clk);
        $display("FAIL mvt N=%0d W=%0d stall=%0d timeout after %0d cycles: %0d of %0d x1, %0d of %0d x2 beats out, %0d of %0d done",
                 N, W, STALL, `MAXCYC, x1_n, TASKS * M, x2_n, TASKS * KB, dn_n, TASKS);
        $finish;
      end
    join_any
    @(posedge clk);
    $display("%0s mvt N=%0d W=%0d stall=%0d cycles=%0d cycles_done=%0d latency=%0d: %0d of %0d outputs differ",
             (x1_bad || x2_bad) ? "FAIL" : "PASS", N, W, STALL,
             (x1_t1 > x2_t1 ? x1_t1 : x2_t1) - st_t0, dn_t0 - st_t0, (x1_t0 < x2_t0 ? x1_t0 : x2_t0) - a_t0,
             x1_bad + x2_bad, TASKS * (M + NC));
    $finish;
  end
endmodule
