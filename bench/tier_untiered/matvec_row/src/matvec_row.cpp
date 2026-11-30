// bench/tier_untiered/matvec_row/src/matvec_row.cpp
// Top for case opt: dot's top (bench/tier_done/dot) with q, one result a row. BEAT walks the
// beats, LANE the W lanes of one beat. A result leaves at the len-th beat of a sum or at the
// run's last beat, and the sum restarts.
#include "matvec_row.h"

void matvec_row(const vec_t A[NB], const vec_t p[NB], acc_t q[M], cfg_t loop_count, cfg_t len) {
    const cfg_t beats = loop_count, T = len;  // read once per run (ap_vld, run_bench.tcl)
    acc_t acc = 0;
    cfg_t cnt = 0;  // beats in the sum in progress
    int o = 0;      // results written
BEAT:
    for (cfg_t b = 0; b < beats; b++) {
        vec_t a = A[b], x = p[b];
        acc_t s = 0;
    LANE:
        for (int l = 0; l < W; l++) {
            s += (acc_t)lane(a, l) * (acc_t)lane(x, l);
        }
        acc_t sum = acc + s;
        if (cnt + 1 == T || b + 1 == beats) {
            q[o++] = sum;
            acc = 0;
            cnt = 0;
        } else {
            acc = sum;
            cnt++;
        }
    }
}
