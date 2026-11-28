# atax

$$y = A^T (A x), \quad A, x \text{ int8},\ t = A x \text{ and } y \text{ int32}$$

snax-forge `kernels/polybench/atax_types.py` at forge's `i8` preset (snax-forge-experiments X118). The streams follow `recipes/atax/atax_v4.json`, forge's one pass over A with a ring buffer; the HLS block holds no more than that form's buffer and bank. The plan is in `docs/HLS_VS_FORGE.md`.

## Ports

Axis, in that order (`src/atax.h`): A row-major, W columns a beat; x's matching W elements, streamed again for every row; y one beat of W int32 a column block after A's last beat. t[i] = A[i] · x is known only at row i's last beat, so the row waits in a buffer of R = 64 / W beats and is added, times t[i], into y's bank of R beats of W while the next row arrives; the last row is added after A's last beat. Run-time pins: `loop_count` (A's beats, M N / W) and `len` (beats a row, N / W, at most R); the run takes `loop_count + len` steps.

## Cases

| Case | Top | What runs |
|---|---|---|
| `opt` | `atax` (`src/atax.cpp`) | `directives_opt.tcl`: `BEAT` (A's beats) and `DRAIN` (the last row, after A) pipelined at II = 1, `LANE` and `DLANE` unrolled: a dot product a row and W multiply-adds of the previous row every cycle. |

Size m64_n64 (full-range random data), W = 8. Bambu builds the same source; XLS's version is dslx-exercises' `kernels/a/atax`.

## What to expect

- 512 + 8 steps plus the pipeline depth; 8 int8 × int8 and 8 int8 × int32 multipliers, the buffer of 8 beats and the bank of 64 int32 sums.

## Results

HCMP1 R7d (28 Nov 2026), 10 ns HLS clock. Vitis's cycles are cosim's (RTL simulation) from `ap_start` to `ap_done`; loop II and iteration latency are csynth's. Bambu's (2026.11) are its testbench's, `tb/atax_tb.sv`: `cycles` from the start pulse to the last output beat, `cycles_done` from the start pulse to `done_port`. Area, timing and energy per point come from snax-forge-experiments' `syn/` (HCMP1 R8).

| case | W | size | cycles | loop | trips | loop II | iteration latency | clock estimate (ns) |
|---|---|---|---|---|---|---|---|---|
| opt | 8 | m64_n64 | 526 | `BEAT` | 512 | 1 | 1 | 6.16 |
| opt | 8 | m64_n64 |  | `DRAIN` | 8 | 1 | 2 | 6.16 |

DSP 0, no RAM (`rtl/a/atax/opt_w8/filelist.f` has no `# ram:` line).

- Bambu: 2,065 cycles (`cycles_done` 2,066), about 4 a step, no loop-pipelining line for either loop: in `BEAT` and in `DRAIN` each loop is still more than one basic block: Bambu turns the access to the completely partitioned buffer and bank, indexed by `k & (R - 1)`, into a switch over 0 to 7 whose default leaves the loop to the function's return, a branch at each access (the CFG of a Bambu run with `--print-dot`, HCMP1 R7c and R7d). The mask keeps the index in range but does not remove the default. Vitis's Verilog is the same circuit as with `bank[k]` (R7c) once its line-numbered names are masked. Every output matches, the stall run passes.
