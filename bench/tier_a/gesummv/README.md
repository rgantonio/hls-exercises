# gesummv

$$\mathit{out} = \alpha A x + \beta B x, \quad A, B, x \text{ int8},\ \alpha, \beta, \mathit{out} \text{ int32}$$

snax-forge `kernels/polybench/gesummv_types.py` at forge's `i8` preset (snax-forge-experiments X118). The streams follow `recipes/gesummv/gesummv_v3.json`, x read once for both products. The plan is in `docs/HLS_VS_FORGE.md`.

## Ports

Axis, in that order (`src/gesummv.h`): A and B row-major, W columns a beat; x's matching W elements, streamed again for every row; out one int32 a row at its last beat. α and β are run-time pins at int32 (forge holds them in a CSR), as are `loop_count` (beats in the run, N N / W) and `len` (beats a row, N / W). The products wrap at 32 bits, as forge's datapath.

## Cases

| Case | Top | What runs |
|---|---|---|
| `opt` | `gesummv` (`src/gesummv.cpp`) | `directives_opt.tcl`: `BEAT` pipelined at II = 1, `LANE` unrolled: two dot products a row, then α and β at the row's last beat. |

Size n64 (full-range random data), W = 8. Bambu builds the same source; XLS's version is dslx-exercises' `kernels/a/gesummv`.

## What to expect

- 512 beats plus the pipeline depth; 16 int8 × int8 multipliers, two adder trees and two int32 multipliers.
