# relu

$$B_i = \max(A_i, 0), \quad A \text{ int8},\ B \text{ int32}$$

snax-forge `kernels/elementwise/relu.py` at forge's `i8` preset: int8 in, int32 out (snax-forge-experiments X118). The plan is in `docs/HLS_VS_FORGE.md`.

## Ports

Axis (A, B): one valid-ready port per array, one beat W lanes. At W = 8 an input beat (`vec_t`) is 8 int8 lanes, 64 bits; an output beat (`vacc_t`) is 8 int32 lanes, 256 bits. Control is `ap_ctrl_hs`. The testbench packs forge's vectors into beats and checks every output exactly.

Run-time pin, as forge's `loopCount`: `loop_count` (beats in the run), 32 bits with `ap_vld`, pulsed with the start (`docs/HLS_VS_FORGE.md` section 2). The size reaches the hardware only through it, so a size runs on the hardware point `rtl/untiered/relu/opt_w8/`.

## Cases

| Case | Top | What runs |
|---|---|---|
| `opt` | `relu` (`src/relu.cpp`) | `directives_opt.tcl`: `BEAT` at II = 1, `LANE` unrolled. |

Size n4096 (full-range random data, `vectors/n4096/`), W = 8. Bambu builds the same source (`bench/bambu.py`, `rtl/untiered/relu/bambu_w8/`).

## What to expect

- As `vecadd`, with a compare and a mux in place of the adder: $N/W$ + 2.
- The cheapest datapath of the set, so the control and the ports are most of the area.

## Results

HCMP1 R4a (28 Nov 2026), 10 ns HLS clock. Cycles are cosim's (RTL simulation) from `ap_start` to `ap_done`, 512 beats. Loop II and iteration latency are csynth's. Area, timing and energy per point come from snax-forge-experiments' `syn/` (HCMP1 R4b). The int64 points (n64, n512, W = 1 to 16) and the `dace` case are in git history up to 0709cf1.

| case | W | size | cycles | cycles / beats | loop II | iteration latency | clock estimate (ns) |
|---|---|---|---|---|---|---|---|
| opt | 8 | n4096 | 514 | 1.00 | 1 | 2 | 2.08 |

Loop: `BEAT`.
