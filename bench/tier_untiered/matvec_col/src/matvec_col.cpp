// bench/tier_untiered/matvec_col/src/matvec_col.cpp
// Top for case opt. BEAT walks the beats, LANE the W lanes of one beat. Each lane keeps its
// own sum; at the len-th beat of a strip, or the run's last beat, the W sums leave as one
// beat and restart.
#include "matvec_col.h"

void matvec_col(const vec_t A[NB], const data_t p[NB], vacc_t q[NS], cfg_t loop_count, cfg_t len) {
    const cfg_t beats = loop_count, T = len;  // read once per run (ap_vld, run_bench.tcl)
    acc_t acc[W];  // each lane's sum in progress, read only after its strip's first beat
#pragma HLS ARRAY_PARTITION variable = acc complete
    cfg_t cnt = 0;  // beats in the sums in progress
    int o = 0;      // beats written
BEAT:
    for (cfg_t b = 0; b < beats; b++) {
        vec_t a = A[b];
        acc_t x = (acc_t)p[b];
        bool last = cnt + 1 == T || b + 1 == beats;
        vacc_t r = 0;  // every lane is written below; = 0 keeps set_lane from reading an indeterminate value (BAM3)
    LANE:
        for (int l = 0; l < W; l++) {
            acc_t s = (cnt == 0 ? (acc_t)0 : acc[l]) + (acc_t)lane(a, l) * x;
            set_lane(r, l, s);
            acc[l] = s;
        }
        if (last) q[o++] = r;
        cnt = last ? 0 : cnt + 1;
    }
}
