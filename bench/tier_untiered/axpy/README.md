# axpy

$$y \leftarrow y + \alpha x, \quad x \text{ int8},\ y, \alpha \text{ int32}$$

snax-forge `kernels/blas/axpy.py` at forge's `i8` preset: x int8, y, alpha and the arithmetic int32 (snax-forge-experiments X118). Forge has no recipe for it yet, so the size follows `vecadd` (n4096). The plan is in `docs/HLS_VS_FORGE.md`.

## Ports

Axis (x, y, y_out): one valid-ready port per array, one beat W lanes. At W = 8 an x beat (`vec_t`) is 8 int8 lanes, 64 bits; a y and a y_out beat (`vacc_t`) are 8 int32 lanes, 256 bits. Control is `ap_ctrl_hs`. The testbench packs forge's vectors into beats and checks every output exactly.

An axis port cannot be read and written in place (forge open item 47), so `y` comes in on `y` and leaves on `y_out`. `alpha` is a scalar: forge would hold it in a CSR, so here it is a run-time pin like `loop_count` (32 bits, `acc_t`, with `ap_vld`, read once per run). Run-time pin, as forge's `loopCount`: `loop_count` (beats in the run), 32 bits with `ap_vld`, pulsed with the start (`docs/HLS_VS_FORGE.md` section 2). The size reaches the hardware only through it, so a size runs on the hardware point `rtl/untiered/axpy/opt_w8/`.

## Cases

| Case | Top | What runs |
|---|---|---|
| `opt` | `axpy` (`src/axpy.cpp`) | `directives_opt.tcl`: `BEAT` at II = 1, `LANE` unrolled: W multipliers (int32 alpha × int8 x at int32) and W adders. |

Size n4096 (full-range random data, `vectors/n4096/`), W = 8. Bambu builds the same source (`bench/bambu.py`, `rtl/untiered/axpy/bambu_w8/`).

## What to expect

- $N/W$ = 512 beats plus the multiplier's and the adder's depth, as `vecmul`.
- More area than `vecmul`: alpha is int32, so each lane's product is 32 × 8 bits, not 8 × 8, and y adds a 256-bit input stream. csynth's estimate has 8,968 LUTs against vecmul's 692.

## Results

HCMP1 R7a (28 Nov 2026), 10 ns HLS clock. Cycles are cosim's (RTL simulation) from `ap_start` to `ap_done`, 512 beats. Loop II and iteration latency are csynth's. Area, timing and energy per point come from snax-forge-experiments' `syn/` (HCMP1 R8). The int64 points (n64, n512, W = 1 to 16) and the `dace` case are in git history up to 2412310.

| case | W | size | cycles | cycles / beats | loop II | iteration latency | clock estimate (ns) |
|---|---|---|---|---|---|---|---|
| opt | 8 | n4096 | 514 | 1.00 | 1 | 2 | 5.51 |

Loop: `BEAT`.
