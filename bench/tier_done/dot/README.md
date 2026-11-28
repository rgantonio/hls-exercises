# dot

$$\mathit{out} = \sum_{i=0}^{N-1} A_i B_i, \quad A, B \text{ int8},\ \mathit{out} \text{ int32}$$

snax-forge `kernels/polybench/dot.py`, with `recipes/dot.json` (vmul then an adder tree) and `recipes/dot_serial.json` (vmul then an accumulator), both chaining two accelerators through L1, at forge's `i8` preset: int8 in, int32 products, sums and output (snax-forge-experiments X118). The plan is in `docs/HLS_VS_FORGE.md`.

## Ports

Axis (A, B, out): one valid-ready port per array. At W = 8 an input beat (`vec_t`) is 8 int8 lanes, 64 bits; `out` carries one int32 (`acc_t`) per result. Control is `ap_ctrl_hs`. The testbench packs forge's vectors into beats and checks every output exactly.

Run-time pins, as forge's `Accumulator`: `loop_count` (beats in the run, N / W) and `len` (beats per result, T), 32 bits with `ap_vld`, pulsed with the start. A result leaves every `len` beats and at the last beat, and the sum restarts. The testbench sets `len = loop_count`, so one sum. The size reaches the hardware only through the pins, so a size runs on the hardware point `rtl/done/dot/opt_w8/`.

## Cases

| Case | Top | What runs |
|---|---|---|
| `opt` | `dot` (`src/dot.cpp`) | `directives_opt.tcl`: `BEAT` pipelined at II = 1, `LANE` unrolled, so a whole beat goes through every cycle. |

Size n4096 (full-range random data, `vectors/n4096/`), W = 8. Bambu builds the same source (`bench/bambu.py`, `rtl/done/dot/bambu_w8/`).

## What to expect

- `opt`: $N/W$ = 512 beats plus the pipeline depth (8 int8 × int8 multipliers, an adder tree, one int32 accumulator). This is the fused form, with no buffer between multiply and sum.
- forge's `i8` point: HCMP1 R4b.

## Results

HCMP1 R4a (28 Nov 2026), 10 ns HLS clock. Cycles are cosim's (RTL simulation) from `ap_start` to `ap_done`, 512 beats. Loop II and iteration latency are csynth's. Area, timing and energy per point come from snax-forge-experiments' `syn/` (HCMP1 R4b). The int64 points (n64, n512, W = 1 to 16) and the `dace` case are in git history up to 0709cf1.

| case | W | size | cycles | cycles / beats | loop II | iteration latency | clock estimate (ns) |
|---|---|---|---|---|---|---|---|
| opt | 8 | n4096 | 514 | 1.00 | 1 | 2 | 5.34 |

Loop: `BEAT`. The multipliers are 8 × 8 to 16 bits (`dot_mul_8s_8s_16_1_1.v`).
