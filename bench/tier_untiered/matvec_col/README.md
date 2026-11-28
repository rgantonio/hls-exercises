# matvec_col

$$q_i = \sum_{j=0}^{N-1} A_{ij} p_j, \quad A, p \text{ int8},\ q \text{ int32}$$

snax-forge `kernels/blas/matvec.py` in its column form (`recipes/matvec/matvec_v7.json`), at forge's `i8` preset: int8 in, int32 products, sums and outputs (snax-forge-experiments X118). The row form is dot's hardware with `len`, so it has no folder of its own. The plan is in `docs/HLS_VS_FORGE.md`.

## Ports

Axis (A, p, q), in forge's streamer order: A a strip of W rows at a time, one column of the strip a beat (lane l of beat s·N + j is A[s·W + l][j]); p one int8 a beat, p[j] with A's column j, streamed again for every strip; q one beat of W int32 sums a strip. Control is `ap_ctrl_hs`; the testbench packs forge's vectors in that order and checks every output exactly.

Run-time pins, as forge's `Mac`: `loop_count` (beats in the run, M / W · N) and `len` (beats per strip, N), 32 bits with `ap_vld`, pulsed with the start.

## Cases

| Case | Top | What runs |
|---|---|---|
| `opt` | `matvec_col` (`src/matvec_col.cpp`) | `directives_opt.tcl`: `BEAT` pipelined at II = 1, `LANE` unrolled: W multiply-adds a cycle, one sum a lane. |

Size m64_n64 (full-range random data), W = 8. Bambu builds the same source; XLS's version is dslx-exercises' `kernels/untiered/matvec_col`.

## What to expect

- $M N / W$ = 512 beats plus the pipeline depth; 8 int8 × int8 multipliers and 8 int32 accumulators.

## Results

HCMP1 R7c and R7d (28 Nov 2026), 10 ns HLS clock. Vitis's cycles are cosim's (RTL simulation) from `ap_start` to `ap_done`; loop II and iteration latency are csynth's. Bambu's (2026.11) are its testbench's, `tb/matvec_col_tb.sv`: `cycles` from the start pulse to the last output beat, `cycles_done` from the start pulse to `done_port`. Area, timing and energy per point come from snax-forge-experiments' `syn/` (HCMP1 R8).

| case | W | size | cycles | loop | trips | loop II | iteration latency | clock estimate (ns) |
|---|---|---|---|---|---|---|---|---|
| opt | 8 | m64_n64 | 514 | `BEAT` | 512 | 1 | 2 | 3.15 |

DSP 0, no RAM (`rtl/untiered/matvec_col/opt_w8/filelist.f` has no `# ram:` line).

- Bambu: 1,024 cycles (`cycles_done` 1,025), 2 a beat, the loop body in two control steps (the reads, then the products, the sums and the predicated q write). `BEAT` is one basic block. Bambu's scheduler logs `resMII=1` and `recMII=1` (verbosity 4): neither a resource nor the loop-carried dependence bounds II above 1, and the loop-free schedule has 7.25 ns of slack at 10 ns. It then tries II 1 and 2 (`maxII=2`) and logs `Loop pipelining not possible for loop (BB2)`, naming no constraint; Bambu's release build has no debug level that would. Every output matches, the stall run passes. (Built in R7c; the reason is from R7d's verbose rebuild.)
