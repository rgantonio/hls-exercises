// bench/tier_a/atax/src/atax.cpp
// Top for case opt. BEAT walks A's beats and then one row more, LANE the W lanes of a beat.
// Each step takes A's next beat into the dot product and the buffer, and adds the previous
// row's beat k, times that row's t, into y's bank, which starts from zero and leaves while
// the last row is added.
#include "atax.h"

void atax(const vec_t A[NB], const vec_t x[NB], vacc_t y[KB], cfg_t loop_count, cfg_t len) {
    const cfg_t beats = loop_count, T = len;  // read once per run (ap_vld, run_bench.tcl)
    vec_t buf[R];
    vacc_t bank[R];
#pragma HLS ARRAY_PARTITION variable = buf complete
#pragma HLS ARRAY_PARTITION variable = bank complete
    acc_t acc = 0;  // t of the row in progress
    acc_t tp = 0;   // t of the previous row
    cfg_t k = 0;    // beat in the row
    int kout = 0;
BEAT:
    for (cfg_t b = 0; b < beats + T; b++) {
        vec_t a = 0, xb = 0;
        if (b < beats) {
            a = A[b];
            xb = x[b];
        }
        vec_t old = buf[k];
        vacc_t cur = bank[k];
        acc_t d = 0;
        vacc_t nv = 0;  // every lane is written below; = 0 keeps set_lane from reading an indeterminate value (BAM3)
    LANE:
        for (int l = 0; l < W; l++) {
            d += (acc_t)lane(a, l) * (acc_t)lane(xb, l);
            acc_t c = b < 2 * T ? (acc_t)0 : lane(cur, l);
            set_lane(nv, l, (acc_t)(c + (acc_t)lane(old, l) * tp));
        }
        if (b >= T) bank[k] = nv;
        if (b >= beats) y[kout++] = nv;
        buf[k] = a;
        acc_t sum = (k == 0 ? (acc_t)0 : acc) + d;
        if (k + 1 == T) {
            tp = sum;
            k = 0;
        } else {
            acc = sum;
            k++;
        }
    }
}
