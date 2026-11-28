// bench/tier_a/atax/src/atax.cpp
// Top for case opt, in two loops so that no read waits on a branch. BEAT walks A's beats: each
// takes A's beat into the dot product and the buffer, and adds the previous row's beat k,
// times that row's t, into y's bank (from zero in the second row; in the first, t is 0 and
// the bank's value unused). DRAIN then adds the last row and writes y. LANE and DLANE walk the
// W lanes of a beat.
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
BEAT:
    for (cfg_t b = 0; b < beats; b++) {
        vec_t a = A[b], xb = x[b];
        const cfg_t ki = k & (R - 1);  // k < len <= R: the mask only tells the tool the index stays in the buffer and bank
        vec_t old = buf[ki];
        vacc_t bk = bank[ki];
        bool first = k == 0, last = k + 1 == T, fresh = b < 2 * T;
        acc_t d = 0;
        vacc_t nv = 0;  // every lane is written below; = 0 keeps set_lane from reading an indeterminate value (BAM3)
    LANE:
        for (int l = 0; l < W; l++) {
            d += (acc_t)lane(a, l) * (acc_t)lane(xb, l);
            acc_t c = fresh ? (acc_t)0 : lane(bk, l);
            set_lane(nv, l, (acc_t)((uacc_t)c + (uacc_t)((acc_t)lane(old, l) * tp)));  // y may pass int32 and wraps
        }
        bank[ki] = nv;
        buf[ki] = a;
        acc_t sum = (first ? (acc_t)0 : acc) + d;
        acc = sum;
        tp = last ? sum : tp;
        k = last ? 0 : k + 1;
    }
    const bool one_row = beats <= T;  // the bank holds nothing yet
DRAIN:
    for (cfg_t j = 0; j < T; j++) {
        const cfg_t ji = j & (R - 1);  // as ki
        vec_t old = buf[ji];
        vacc_t bk = bank[ji];
        vacc_t nv = 0;  // every lane is written below; = 0 keeps set_lane from reading an indeterminate value (BAM3)
    DLANE:
        for (int l = 0; l < W; l++) {
            acc_t c = one_row ? (acc_t)0 : lane(bk, l);
            set_lane(nv, l, (acc_t)((uacc_t)c + (uacc_t)((acc_t)lane(old, l) * tp)));  // y may pass int32 and wraps
        }
        y[j] = nv;
    }
}
