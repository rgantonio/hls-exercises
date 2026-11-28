# bicg

$$q = A p, \quad s = A^T r, \quad A, p, r \text{ int8},\ q, s \text{ int32}$$

snax-forge `kernels/polybench/bicg_types.py` at forge's `i8` preset (snax-forge-experiments X118). The streams follow `recipes/bicg/bicg_v4.json`, forge's one pass over A; the HLS block holds no more than that form's bank. The plan is in `docs/HLS_VS_FORGE.md`.

## Ports

Axis, in that order (`src/bicg.h`): A row-major, W columns a beat; p's matching W elements, streamed again for every row; r one element a row at its first beat; q one int32 a row at its last beat; s one beat of W int32 a column block in the last row. Between rows s's sums stay in a bank of R = 64 / W beats of W, from zero. Run-time pins: `loop_count` (beats in the run, M N / W) and `len` (beats a row, N / W, at most R).

## Cases

| Case | Top | What runs |
|---|---|---|
| `opt` | `bicg` (`src/bicg.cpp`) | `directives_opt.tcl`: `BEAT` pipelined at II = 1, `LANE` unrolled. |

Size m64_n64 (full-range random data), W = 8. Bambu builds the same source; XLS's version is dslx-exercises' `kernels/a/bicg`.

## What to expect

- 512 beats plus the pipeline depth; mvt's hardware without the start values.

## Results

HCMP1 R7b (28 Nov 2026), 10 ns HLS clock. Vitis's cycles are cosim's (RTL simulation) from `ap_start` to `ap_done`; loop II and iteration latency are csynth's. Bambu's (2026.11) are its testbench's, `tb/bicg_tb.sv`: `cycles` from the start pulse to the last output beat, `cycles_done` from the start pulse to `done_port`. Area, timing and energy per point come from snax-forge-experiments' `syn/` (HCMP1 R8).

| case | W | size | cycles | BEAT trips | loop II | iteration latency | clock estimate (ns) |
|---|---|---|---|---|---|---|---|
| opt | 8 | m64_n64 | 514 | 512 | 1 | 2 | 5.44 |

Loop: `BEAT`. DSP 0, no RAM (`rtl/a/bicg/opt_w8/filelist.f` has no `# ram:` line).

- Bambu: 2,048 cycles (`cycles_done` 2,049), 4 a beat: Bambu does not pipeline `BEAT` (no loop-pipelining line in its log); the bank is registers (no memory module); every output matches, the stall run passes.
