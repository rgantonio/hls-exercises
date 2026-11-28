// bench/tier_untiered/matvec_col/src/matvec_col.cpp
// Top for case opt. BEAT walks the beats, LANE the W lanes of one. Each lane keeps its own
// sum, all W in one beat-wide register; at the len-th beat of a strip, or the run's last
// beat, the W sums leave as one beat and restart. The loop body has one branch, around the
// write, so Bambu can pipeline it (one basic block after if-conversion, as dot's).
#include "matvec_col.h"

void matvec_col(const vec_t A[NB], const data_t p[NB], vacc_t q[NS], cfg_t loop_count, cfg_t len) {
    const cfg_t beats = loop_count, T = len;  // read once per run (ap_vld, run_bench.tcl)
    vacc_t acc = 0;  // the W sums in progress
    cfg_t cnt = 0;   // beats in the sums in progress
    int o = 0;       // beats written
BEAT:
    for (cfg_t b = 0; b < beats; b++) {
        vec_t a = A[b];
        acc_t x = (acc_t)p[b];
        bool first = cnt == 0;
        bool last = cnt + 1 == T || b + 1 == beats;
        vacc_t r = 0;  // every lane is written below; = 0 keeps set_lane from reading an indeterminate value (BAM3)
    LANE:
        for (int l = 0; l < W; l++) {
            acc_t s = (first ? (acc_t)0 : lane(acc, l)) + (acc_t)lane(a, l) * x;
            set_lane(r, l, s);
        }
        acc = r;
        if (last) q[o++] = r;
        cnt = last ? 0 : cnt + 1;
    }
}
