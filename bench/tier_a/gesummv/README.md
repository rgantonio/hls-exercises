# gesummv

$$\mathit{out} = \alpha A x + \beta B x, \quad A, B, x \text{ int8},\ \alpha, \beta, \mathit{out} \text{ int32}$$

snax-forge `kernels/polybench/gesummv_types.py` at forge's `i8` preset (snax-forge-experiments X118). The streams follow `recipes/gesummv/gesummv_v3.json`, x read once for both products. The plan is in `docs/HLS_VS_FORGE.md`.

## Ports

Axis, in that order (`src/gesummv.h`): A and B row-major, W columns a beat; x's matching W elements, streamed again for every row; out one int32 a row at its last beat. α and β are run-time pins at int32 (forge holds them in a CSR), as are `loop_count` (beats in the run, N N / W) and `len` (beats a row, N / W). The products wrap at 32 bits, as forge's datapath.

## Cases

| Case | Top | What runs |
|---|---|---|
| `opt` | `gesummv` (`src/gesummv.cpp`) | `directives_opt.tcl`: `BEAT` pipelined at II = 1, `LANE` unrolled: two dot products a row sharing x, each beat's α · (A's part) + β · (B's part) added to the row's result. |

Size n64 (full-range random data), W = 8. Bambu builds the same source; XLS's version is dslx-exercises' `kernels/a/gesummv`.

## What to expect

- 512 beats plus the pipeline depth; 16 int8 × int8 multipliers, two adder trees and two int32 multipliers.

## Results

HCMP1 R7d (28 Nov 2026), 10 ns HLS clock. Vitis's cycles are cosim's (RTL simulation) from `ap_start` to `ap_done`; loop II and iteration latency are csynth's. Bambu's (2026.11) are its testbench's, `tb/gesummv_tb.sv`: `cycles` from the start pulse to the last output beat, `cycles_done` from the start pulse to `done_port`. Area, timing and energy per point come from snax-forge-experiments' `syn/` (HCMP1 R8).

| case | W | size | cycles | loop | trips | loop II | iteration latency | clock estimate (ns) |
|---|---|---|---|---|---|---|---|---|
| opt | 8 | n64 | 514 | `BEAT` | 512 | 1 | 2 | 5.06 |

DSP 0, no RAM (`rtl/a/gesummv/opt_w8/filelist.f` has no `# ram:` line).

- Bambu: 1,024 cycles (`cycles_done` 1,025), 2 a beat. `BEAT` is now one basic block, the reads in one control step and the products, sums and predicated `out` write in the next. Bambu's scheduler logs `resMII=1` and `recMII=1` (verbosity 4): neither a resource nor the loop-carried dependence bounds II above 1, and the loop-free schedule has 7.25 ns of slack at 10 ns. It then tries II 1 and 2 (`maxII=2`) and logs `Loop pipelining not possible for loop (BB2)`, naming no constraint; Bambu's release build has no debug level that would. Every output matches, the stall run passes.
