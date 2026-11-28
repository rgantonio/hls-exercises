# mvt

$$x_1 \leftarrow x_1 + A y_1, \quad x_2 \leftarrow x_2 + A^T y_2, \quad A, y_1, y_2 \text{ int8},\ x_1, x_2 \text{ int32}$$

snax-forge `kernels/polybench/mvt_types.py` at forge's `i8` preset (snax-forge-experiments X118). The streams follow `recipes/mvt/mvt_v6.json`, forge's one pass over A; the HLS block holds no more than that form's bank. The plan is in `docs/HLS_VS_FORGE.md`.

## Ports

Axis, in that order (`src/mvt.h`): A row-major, W columns a beat; y1's matching W elements, streamed again for every row; y2 and x1's start value, one element a row at its first beat; x2's start values, one beat of W a column block in the first row; x1 one int32 a row at its last beat; x2 one beat of W int32 a column block in the last row. Between rows x2's sums stay in a bank of R = 64 / W beats of W. Run-time pins: `loop_count` (beats in the run, M N / W) and `len` (beats a row, N / W, at most R).

## Cases

| Case | Top | What runs |
|---|---|---|
| `opt` | `mvt` (`src/mvt.cpp`) | `directives_opt.tcl`: `BEAT` pipelined at II = 1, `LANE` unrolled: a dot product a row and W multiply-adds into the bank every cycle. |

Size m64_n64 (full-range random data), W = 8. Bambu builds the same source; XLS's version is dslx-exercises' `kernels/a/mvt`.

## What to expect

- 512 beats plus the pipeline depth; 16 int8 × int8 multipliers, a dot's adder tree, and the bank of 64 int32 sums.

## Results

HCMP1 R7c (28 Nov 2026), 10 ns HLS clock, from the sources that compute everything every beat and branch only around the per-row reads and writes. Vitis's cycles are cosim's (RTL simulation) from `ap_start` to `ap_done`; loop II and iteration latency are csynth's. Bambu's (2026.11) are its testbench's, `tb/mvt_tb.sv`: `cycles` from the start pulse to the last output beat, `cycles_done` from the start pulse to `done_port`. Area, timing and energy per point come from snax-forge-experiments' `syn/` (HCMP1 R8).

| case | W | size | cycles | loop | trips | loop II | iteration latency | clock estimate (ns) |
|---|---|---|---|---|---|---|---|---|
| opt | 8 | m64_n64 | 514 | `BEAT` | 512 | 1 | 2 | 5.85 |

DSP 0, no RAM (`rtl/a/mvt/opt_w8/filelist.f` has no `# ram:` line).

- Bambu: 3,072 cycles (`cycles_done` 3,073), 6 a beat, no loop-pipelining line: the loop is still more than one basic block: indexing the completely partitioned bank by the beat-in-row counter k becomes a switch over k, and its out-of-range default (k ≥ 8, never taken) leaves the loop to the function's return, a branch at each access (the CFG of a Bambu run with `--print-dot`, HCMP1 R7c). The per-row reads are predicated, not what splits it. Every output matches, the stall run passes.
