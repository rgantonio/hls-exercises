// tb/matvec_col_tb.sv: testbench for a Bambu matvec_col point (q = A p in the column form, W lanes on q's index: EI bits a lane in, EO out).
// From dslx-exercises' tb/matvec_col_tb.sv (tb/SOURCE), with bambu_ctl (tb/bambu.svh) in place
// of the cfg channel; the run-time pins are constants held for the whole run.
// Compile-time defines (bench/bambu.py sets them): DUT (the top module, Bambu's mangled C++ name), W, EI, EO, N (elements of A, M * N), NOUT (q's elements, M), LOOP_COUNT (beats per task, M / W * N), LEN (beats per strip, N), STALL (0: cycle run, 1: stall run), MAXCYC (watchdog).
// The vector files IN_A.hex (row-major), IN_p.hex and EXP_q.hex are in the simulation folder. A is streamed a strip of W rows at a time, one column a beat, and p again for every strip (str_src in common.svh).
// Prints one line: PASS|FAIL matvec_col N=.. W=.. stall=.. cycles=.. cycles_done=.. latency=..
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
`define N 64
`endif
`ifndef NOUT
`define NOUT 8
`endif
`ifndef LOOP_COUNT
`define LOOP_COUNT (`N / `W)
`endif
`ifndef LEN
`define LEN (`N / `NOUT)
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
  localparam int NOUT = `NOUT;
  localparam int NC = `LEN;  // columns of A, p's length
  localparam int STALL = `STALL;
  localparam int TASKS = STALL ? 2 : 1;

  logic clk = 1'b0, rst = 1'b1;
  always #5 clk = ~clk;  // 10 ns
  int cycle = 0;
  always @(posedge clk) cycle <= cycle + 1;

  logic start, done;
  logic [EI*W-1:0] a_d;
  logic [EI-1:0] p_d;
  logic [EO*W-1:0] q_d;
  logic a_v, a_r, p_v, p_r, q_v, q_r;
  int st_n, dn_n, st_t0, dn_t0, a_n, a_t0, p_n, p_t0, q_n, q_bad, q_t0, q_t1;

  bambu_ctl #(.TASKS(TASKS)) u_ctl (
      .clk(clk), .rst(rst), .cycle(cycle), .start(start), .done(done),
      .started(st_n), .finished(dn_n), .t_first(st_t0), .t_done_first(dn_t0));
  str_src #(.W(W), .EW(EI), .NELEM(N), .NBEATS(`LOOP_COUNT), .BI(NC), .SO(W * NC), .SI(1), .SL(NC),
            .FILE("IN_A.hex"), .TASKS(TASKS), .STALL(STALL), .SEED(11)) u_a (
      .clk(clk), .rst(rst), .cycle(cycle), .data(a_d), .valid(a_v), .ready(a_r), .sent(a_n), .t_first(a_t0));
  str_src #(.W(1), .EW(EI), .NELEM(NC), .NBEATS(`LOOP_COUNT), .BI(NC), .SO(0), .SI(1), .SL(0),
            .FILE("IN_p.hex"), .TASKS(TASKS), .STALL(STALL), .SEED(23)) u_p (
      .clk(clk), .rst(rst), .cycle(cycle), .data(p_d), .valid(p_v), .ready(p_r), .sent(p_n), .t_first(p_t0));
  beat_chk #(.W(W), .EW(EO), .NELEM(NOUT), .FILE("EXP_q.hex"), .NAME("q"), .STALL(STALL), .SEED(37)) u_q (
      .clk(clk), .rst(rst), .cycle(cycle), .data(q_d), .valid(q_v), .ready(q_r),
      .got(q_n), .bad(q_bad), .t_first(q_t0), .t_last(q_t1));

  `DUT dut (
      .clock(clk), .reset(~rst), .start_port(start), .done_port(done),
      .loop_count(32'(`LOOP_COUNT)), .len(32'(`LEN)),
      .A_TDATA(a_d), .A_TVALID(a_v), .A_TREADY(a_r),
      .p_TDATA(p_d), .p_TVALID(p_v), .p_TREADY(p_r),
      .q_TDATA(q_d), .q_TVALID(q_v), .q_TREADY(q_r));

  initial begin
    repeat (3) @(posedge clk);
    rst <= 1'b0;
    fork
      wait (q_n == TASKS * (NOUT / W) && dn_n == TASKS);
      begin
        repeat (`MAXCYC) @(posedge clk);
        $display("FAIL matvec_col N=%0d W=%0d stall=%0d timeout after %0d cycles: %0d of %0d beats out, %0d of %0d done",
                 N, W, STALL, `MAXCYC, q_n, TASKS * (NOUT / W), dn_n, TASKS);
        $finish;
      end
    join_any
    @(posedge clk);
    $display("%0s matvec_col N=%0d W=%0d stall=%0d cycles=%0d cycles_done=%0d latency=%0d: %0d of %0d lanes differ",
             q_bad ? "FAIL" : "PASS", N, W, STALL, q_t1 - st_t0, dn_t0 - st_t0, q_t0 - a_t0, q_bad, TASKS * NOUT);
    $finish;
  end
endmodule
