// tb/atax_tb.sv: testbench for a Bambu atax point (y = A^T (A x), W lanes a beat: EI bits a lane in, EO out).
// From dslx-exercises' tb/atax_tb.sv (tb/SOURCE), with bambu_ctl (tb/bambu.svh) in place
// of the cfg channel; the run-time pins are constants held for the whole run.
// Compile-time defines (bench/bambu.py sets them): DUT (the top module, Bambu's mangled C++ name), W, EI, EO, N (elements of A, M * N), NOUT (y's elements, N), LOOP_COUNT (A's beats per task, M * N / W), LEN (beats a row, N / W), STALL (0: cycle run, 1: stall run), MAXCYC (watchdog).
// The vector files IN_A.hex, IN_x.hex and EXP_y.hex are in the simulation folder. The streams follow recipes/atax/atax_v4.json's order (kernels/a/atax/atax.x): x again for every row (str_src in common.svh).
// Prints one line: PASS|FAIL atax N=.. W=.. stall=.. cycles=.. cycles_done=.. latency=..
//   cycles:      last output beat minus the start pulse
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
`ifndef NOUT
`define NOUT 16
`endif
`ifndef LOOP_COUNT
`define LOOP_COUNT (`N / `W)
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
  localparam int KB = `LEN;     // beats a row
  localparam int NC = KB * W;   // columns of A, y's length
  localparam int STALL = `STALL;
  localparam int TASKS = STALL ? 2 : 1;

  logic clk = 1'b0, rst = 1'b1;
  always #5 clk = ~clk;  // 10 ns
  int cycle = 0;
  always @(posedge clk) cycle <= cycle + 1;

  logic start, done;
  logic [EI*W-1:0] a_d, x_d;
  logic [EO*W-1:0] y_d;
  logic a_v, a_r, x_v, x_r, y_v, y_r;
  int st_n, dn_n, st_t0, dn_t0, a_n, a_t0, x_n, x_t0, y_n, y_bad, y_t0, y_t1;

  bambu_ctl #(.TASKS(TASKS)) u_ctl (
      .clk(clk), .rst(rst), .cycle(cycle), .start(start), .done(done),
      .started(st_n), .finished(dn_n), .t_first(st_t0), .t_done_first(dn_t0));
  beat_src #(.W(W), .EW(EI), .NELEM(N), .FILE("IN_A.hex"), .TASKS(TASKS), .STALL(STALL), .SEED(11)) u_a (
      .clk(clk), .rst(rst), .cycle(cycle), .data(a_d), .valid(a_v), .ready(a_r), .sent(a_n), .t_first(a_t0));
  str_src #(.W(W), .EW(EI), .NELEM(NC), .NBEATS(`LOOP_COUNT), .BI(KB), .SO(0), .SI(W), .SL(1),
            .FILE("IN_x.hex"), .TASKS(TASKS), .STALL(STALL), .SEED(23)) u_x (
      .clk(clk), .rst(rst), .cycle(cycle), .data(x_d), .valid(x_v), .ready(x_r), .sent(x_n), .t_first(x_t0));
  beat_chk #(.W(W), .EW(EO), .NELEM(NC), .FILE("EXP_y.hex"), .NAME("y"), .STALL(STALL), .SEED(37)) u_y (
      .clk(clk), .rst(rst), .cycle(cycle), .data(y_d), .valid(y_v), .ready(y_r),
      .got(y_n), .bad(y_bad), .t_first(y_t0), .t_last(y_t1));

  `DUT dut (
      .clock(clk), .reset(~rst), .start_port(start), .done_port(done),
      .loop_count(32'(`LOOP_COUNT)), .len(32'(`LEN)),
      .A_TDATA(a_d), .A_TVALID(a_v), .A_TREADY(a_r),
      .x_TDATA(x_d), .x_TVALID(x_v), .x_TREADY(x_r),
      .y_TDATA(y_d), .y_TVALID(y_v), .y_TREADY(y_r));

  initial begin
    repeat (3) @(posedge clk);
    rst <= 1'b0;
    fork
      wait (y_n == TASKS * KB && dn_n == TASKS);
      begin
        repeat (`MAXCYC) @(posedge clk);
        $display("FAIL atax N=%0d W=%0d stall=%0d timeout after %0d cycles: %0d of %0d beats out, %0d of %0d done",
                 N, W, STALL, `MAXCYC, y_n, TASKS * KB, dn_n, TASKS);
        $finish;
      end
    join_any
    @(posedge clk);
    $display("%0s atax N=%0d W=%0d stall=%0d cycles=%0d cycles_done=%0d latency=%0d: %0d of %0d lanes differ",
             y_bad ? "FAIL" : "PASS", N, W, STALL, y_t1 - st_t0, dn_t0 - st_t0, y_t0 - a_t0, y_bad, TASKS * NC);
    $finish;
  end
endmodule
