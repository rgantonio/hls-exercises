# Bambu, tier done

Written by `bench/bambu.py` from `results_staging/bambu_cycles.csv`. Case `bambu` on `bambu-2026.11`: Bambu's default setup plus `#pragma HLS unroll` on LANE, `--device-name=nangate45`, 10 ns. Cycles from the start pulse to the last output beat (or result), every stream without stalls; cycles per beat in brackets. `cycles_done` (start to `done_port`) is in the second table. A failed point shows its status.

## dot

| size | W = 8 |
|---|---|
| n4096 | 513 (1.00) |

| W | FSM states | loop pipelining | cycles_done (n4096) | latency (n4096) | portable |
|---|---|---|---|---|---|
| 8 | 8 | BB2 II=1 lat=2 | 514 | 512 | yes |

## vecadd

| size | W = 8 |
|---|---|
| n4096 | 513 (1.00) |

| W | FSM states | loop pipelining | cycles_done (n4096) | latency (n4096) | portable |
|---|---|---|---|---|---|
| 8 | 8 | BB2 II=1 lat=2 | 514 | 1 | yes |

## vecmul

| size | W = 8 |
|---|---|
| n4096 | 513 (1.00) |

| W | FSM states | loop pipelining | cycles_done (n4096) | latency (n4096) | portable |
|---|---|---|---|---|---|
| 8 | 8 | BB2 II=1 lat=2 | 514 | 1 | yes |

## vsum

| size | W = 8 |
|---|---|
| n4096 | 513 (1.00) |

| W | FSM states | loop pipelining | cycles_done (n4096) | latency (n4096) | portable |
|---|---|---|---|---|---|
| 8 | 8 | BB2 II=1 lat=2 | 514 | 512 | yes |
