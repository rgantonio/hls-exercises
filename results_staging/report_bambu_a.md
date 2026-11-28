# Bambu, tier a

Written by `bench/bambu.py` from `results_staging/bambu_cycles.csv`. Case `bambu` on `bambu-2026.11`: Bambu's default setup plus `#pragma HLS unroll` on LANE, `--device-name=nangate45`, 10 ns. Cycles from the start pulse to the last output beat (or result), every stream without stalls; cycles per beat in brackets. `cycles_done` (start to `done_port`) is in the second table. A failed point shows its status.

## atax

| size | W = 8 |
|---|---|
| m64_n64 | 2065 (4.03) |

| W | FSM states | loop pipelining | cycles_done (m64_n64) | latency (m64_n64) | portable |
|---|---|---|---|---|---|
| 8 | 12 | - | 2066 | 2050 | yes |

## bicg

| size | W = 8 |
|---|---|
| m64_n64 | 2048 (4.00) |

| W | FSM states | loop pipelining | cycles_done (m64_n64) | latency (m64_n64) | portable |
|---|---|---|---|---|---|
| 8 | 10 | - | 2049 | 31 | yes |

## gesummv

| size | W = 8 |
|---|---|
| n64 | 1024 (128.00) |

| W | FSM states | loop pipelining | cycles_done (n64) | latency (n64) | portable |
|---|---|---|---|---|---|
| 8 | 6 | BB2 not possible | 1025 | 15 | yes |

## mvt

| size | W = 8 |
|---|---|
| m64_n64 | 3072 (6.00) |

| W | FSM states | loop pipelining | cycles_done (m64_n64) | latency (m64_n64) | portable |
|---|---|---|---|---|---|
| 8 | 12 | - | 3073 | 46 | yes |
