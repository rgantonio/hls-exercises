// bench/tier_done/vecadd/src/vecadd.cpp
// Top for cases unopt and opt; only the directives differ. BEAT walks the beats,
// LANE the W lanes of one beat. The beat count is the run-time pin loop_count.
#include "vecadd.h"

void vecadd(const vec_t A[NB], const vec_t B[NB], vacc_t C[NB], cfg_t loop_count) {
    const cfg_t beats = loop_count;  // read once per run (ap_vld, run_bench.tcl)
BEAT:
    for (cfg_t b = 0; b < beats; b++) {
        vec_t a = A[b], bb = B[b];
        vacc_t c = 0;  // every lane is written below; = 0 keeps set_lane from reading an indeterminate value (BAM3)
    LANE:
        for (int l = 0; l < W; l++) {
            set_lane(c, l, (acc_t)((acc_t)lane(a, l) + (acc_t)lane(bb, l)));
        }
        C[b] = c;
    }
}
