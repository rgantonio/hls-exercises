# vecmul

$$C = A \odot B, \quad A, B \text{ int8},\ C \text{ int32}$$

snax-forge `kernels/polybench/vecmul.py` at forge's `i8` preset: int8 in, int32 products and outputs (snax-forge-experiments X118). The plan is in `docs/HLS_VS_FORGE.md`.

## Ports

Axis (A, B, C): one valid-ready port per array, one beat W lanes. At W = 8 an input beat (`vec_t`) is 8 int8 lanes, 64 bits; an output beat (`vacc_t`) is 8 int32 lanes, 256 bits. Control is `ap_ctrl_hs`. The testbench packs forge's vectors into beats and checks every output exactly.

Run-time pin, as forge's `loopCount`: `loop_count` (beats in the run, N / W), 32 bits with `ap_vld`, pulsed with the start. The size reaches the hardware only through the pin, so a size runs on the hardware point `rtl/done/vecmul/opt_w8/`.

## Cases

| Case | Top | What runs |
|---|---|---|
| `opt` | `vecmul` (`src/vecmul.cpp`) | `directives_opt.tcl`: `BEAT` pipelined at II = 1, `LANE` unrolled, so a whole beat goes through every cycle. |

Size n4096 (full-range random data, `vectors/n4096/`), W = 8. Bambu builds the same source (`bench/bambu.py`, `rtl/done/vecmul/bambu_w8/`).

## What to expect

- As `vecadd`, with 8 int8 × int8 products at int32 in place of the adders: $N/W$ = 512 beats plus the pipeline depth.
- DSP 0 in csynth's estimate.
- forge's `i8` point: HCMP1 R8.

## Results

HCMP1 R7a (28 Nov 2026), 10 ns HLS clock. Cycles are cosim's (RTL simulation) from `ap_start` to `ap_done`, 512 beats. Loop II and iteration latency are csynth's. Area, timing and energy per point come from snax-forge-experiments' `syn/` (HCMP1 R8). The int64 points (n64, n512, W = 1 to 16) and the `dace` case are in git history up to 2412310.

| case | W | size | cycles | cycles / beats | loop II | iteration latency | clock estimate (ns) |
|---|---|---|---|---|---|---|---|
| opt | 8 | n4096 | 514 | 1.00 | 1 | 2 | 1.45 |

Loop: `BEAT`.
