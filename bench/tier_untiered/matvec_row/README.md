# matvec_row

$$q_i = \sum_{j=0}^{N-1} A_{ij} p_j, \quad A, p \text{ int8},\ q \text{ int32}$$

snax-forge `kernels/blas/matvec.py` in its row form (`recipes/matvec/matvec_v3.json`), at forge's `i8` preset: int8 in, int32 products, sums and outputs (snax-forge-experiments X118). The top is dot's (`bench/tier_done/dot`) with one result a row: the same engine, run with `len` = N / W. The plan is in `docs/HLS_VS_FORGE.md`.

## Ports

Axis (A, p, q), in forge's streamer order: A row by row, W columns a beat (lane l of beat i·N/W + k is A[i][k·W + l]); p W elements a beat with A's, streamed again for every row; q one int32 a row. Control is `ap_ctrl_hs`; the testbench packs forge's vectors in that order and checks every output exactly.

Run-time pins, as forge's `Accumulator`: `loop_count` (beats in the run, M · N / W) and `len` (beats per row, N / W), 32 bits with `ap_vld`, pulsed with the start.

## Cases

| Case | Top | What runs |
|---|---|---|
| `opt` | `matvec_row` (`src/matvec_row.cpp`) | `directives_opt.tcl`: `BEAT` pipelined at II = 1, `LANE` unrolled: W multiplies and an adder tree a cycle, one sum. |

Size m64_n64 (full-range random data, the same vectors as `matvec_col`), W = 8. Bambu builds the same source; XLS's version is dslx-exercises' `kernels/untiered/matvec_row`.

## What to expect

- $M N / W$ = 512 beats plus the pipeline depth; 8 int8 × int8 multipliers, an adder tree and one int32 accumulator, as dot's.
