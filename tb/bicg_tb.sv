// tb/bicg_tb.sv: testbench for a Bambu bicg point (q = A p, s = A^T r, W lanes a beat: EI bits a lane in, EO out).
// From dslx-exercises' tb/bicg_tb.sv (tb/SOURCE), with bambu_ctl (tb/bambu.svh) in place
// of the cfg channel; the run-time pins are constants held for the whole run.
// Compile-time defines (bench/bambu.py sets them): DUT (the top module, Bambu's mangled C++ name), W, EI, EO, N (elements of A, M * N), LOOP_COUNT (beats per task, M * N / W), LEN (beats a row, N / W), STALL (0: cycle run, 1: stall run), MAXCYC (watchdog).
// The vector files IN_A.hex, IN_p.hex, IN_r.hex, EXP_q.hex and EXP_s.hex are in the simulation folder. The streams follow recipes/bicg/bicg_v4.json's order (kernels/a/bicg/bicg.x): p again for every row (str_src in common.svh).
// Prints one line: PASS|FAIL bicg N=.. W=.. stall=.. cycles=.. cycles_done=.. latency=..
//   cycles:      the last output beat (q or s) minus the start pulse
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
  logic [EI*W-1:0] a_d, p_d;
  logic [EI-1:0] r_d;
  logic [EO-1:0] q_d;
  logic [EO*W-1:0] s_d;
  logic a_v, a_r, p_v, p_r, r_v, r_r, q_v, q_r, s_v, s_r;
  int st_n, dn_n, st_t0, dn_t0, a_n, a_t0, p_n, p_t0, r_n, r_t0;
  int q_n, q_bad, q_t0, q_t1, s_n, s_bad, s_t0, s_t1;

  bambu_ctl #(.TASKS(TASKS)) u_ctl (
      .clk(clk), .rst(rst), .cycle(cycle), .start(start), .done(done),
      .started(st_n), .finished(dn_n), .t_first(st_t0), .t_done_first(dn_t0));
  beat_src #(.W(W), .EW(EI), .NELEM(N), .FILE("IN_A.hex"), .TASKS(TASKS), .STALL(STALL), .SEED(11)) u_a (
      .clk(clk), .rst(rst), .cycle(cycle), .data(a_d), .valid(a_v), .ready(a_r), .sent(a_n), .t_first(a_t0));
  str_src #(.W(W), .EW(EI), .NELEM(NC), .NBEATS(`LOOP_COUNT), .BI(KB), .SO(0), .SI(W), .SL(1),
            .FILE("IN_p.hex"), .TASKS(TASKS), .STALL(STALL), .SEED(23)) u_p (
      .clk(clk), .rst(rst), .cycle(cycle), .data(p_d), .valid(p_v), .ready(p_r), .sent(p_n), .t_first(p_t0));
  beat_src #(.W(1), .EW(EI), .NELEM(M), .FILE("IN_r.hex"), .TASKS(TASKS), .STALL(STALL), .SEED(29)) u_r (
      .clk(clk), .rst(rst), .cycle(cycle), .data(r_d), .valid(r_v), .ready(r_r), .sent(r_n), .t_first(r_t0));
  beat_chk #(.W(1), .EW(EO), .NELEM(M), .FILE("EXP_q.hex"), .NAME("q"), .STALL(STALL), .SEED(37)) u_q (
      .clk(clk), .rst(rst), .cycle(cycle), .data(q_d), .valid(q_v), .ready(q_r),
      .got(q_n), .bad(q_bad), .t_first(q_t0), .t_last(q_t1));
  beat_chk #(.W(W), .EW(EO), .NELEM(NC), .FILE("EXP_s.hex"), .NAME("s"), .STALL(STALL), .SEED(43)) u_s (
      .clk(clk), .rst(rst), .cycle(cycle), .data(s_d), .valid(s_v), .ready(s_r),
      .got(s_n), .bad(s_bad), .t_first(s_t0), .t_last(s_t1));

  `DUT dut (
      .clock(clk), .reset(~rst), .start_port(start), .done_port(done),
      .loop_count(32'(`LOOP_COUNT)), .len(32'(`LEN)),
      .A_TDATA(a_d), .A_TVALID(a_v), .A_TREADY(a_r),
      .p_TDATA(p_d), .p_TVALID(p_v), .p_TREADY(p_r),
      .r_TDATA(r_d), .r_TVALID(r_v), .r_TREADY(r_r),
      .q_TDATA(q_d), .q_TVALID(q_v), .q_TREADY(q_r),
      .s_TDATA(s_d), .s_TVALID(s_v), .s_TREADY(s_r));

  initial begin
    repeat (3) @(posedge clk);
    rst <= 1'b0;
    fork
      wait (q_n == TASKS * M && s_n == TASKS * KB && dn_n == TASKS);
      begin
        repeat (`MAXCYC) @(posedge clk);
        $display("FAIL bicg N=%0d W=%0d stall=%0d timeout after %0d cycles: %0d of %0d q, %0d of %0d s beats out, %0d of %0d done",
                 N, W, STALL, `MAXCYC, q_n, TASKS * M, s_n, TASKS * KB, dn_n, TASKS);
        $finish;
      end
    join_any
    @(posedge clk);
    $display("%0s bicg N=%0d W=%0d stall=%0d cycles=%0d cycles_done=%0d latency=%0d: %0d of %0d outputs differ",
             (q_bad || s_bad) ? "FAIL" : "PASS", N, W, STALL,
             (q_t1 > s_t1 ? q_t1 : s_t1) - st_t0, dn_t0 - st_t0, (q_t0 < s_t0 ? q_t0 : s_t0) - a_t0,
             q_bad + s_bad, TASKS * (M + NC));
    $finish;
  end
endmodule
