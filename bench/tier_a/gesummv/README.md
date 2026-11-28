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

HCMP1 R7c (28 Nov 2026), 10 ns HLS clock, from the sources that compute everything every beat and branch only around the per-row reads and writes. Vitis's cycles are cosim's (RTL simulation) from `ap_start` to `ap_done`; loop II and iteration latency are csynth's. Bambu's (2026.11) are its testbench's, `tb/gesummv_tb.sv`: `cycles` from the start pulse to the last output beat, `cycles_done` from the start pulse to `done_port`. Area, timing and energy per point come from snax-forge-experiments' `syn/` (HCMP1 R8).

| case | W | size | cycles | loop | trips | loop II | iteration latency | clock estimate (ns) |
|---|---|---|---|---|---|---|---|---|
| opt | 8 | n64 | 514 | `BEAT` | 512 | 1 | 2 | 5.34 |

DSP 0, no RAM (`rtl/a/gesummv/opt_w8/filelist.f` has no `# ram:` line).

- Bambu: 1,599 cycles (`cycles_done` 1,601), about 3 a beat, no loop-pipelining line: `BEAT` is three basic blocks; the branch on a row's last beat (`cnt == len`) leads to a block holding `beta` times B's sum, the add and the `out` write (the compiler sank the product into the write's branch), so the branch holds more than the write. Every output matches, the stall run passes.
