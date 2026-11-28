// bench/tier_a/bicg/src/bicg.cpp
// Top for case opt. BEAT walks A's beats, LANE the W lanes of one. Half 1 is a dot product a
// row; half 2 adds A's beat times the row's r into s's bank, which starts from zero in the
// first row and leaves in the last. Everything is computed every beat; only the reads and
// writes of the per-row streams and of s are in branches, as few as the streams allow.
#include "bicg.h"

void bicg(const vec_t A[NB], const vec_t p[NB], const data_t r[M], acc_t q[M], vacc_t s[KB], cfg_t loop_count,
          cfg_t len) {
    const cfg_t beats = loop_count, T = len;  // read once per run (ap_vld, run_bench.tcl)
    vacc_t bank[R];
#pragma HLS ARRAY_PARTITION variable = bank complete
    acc_t acc = 0;  // half 1's sum in progress
    acc_t rv = 0;   // the row's r, at acc_t
    cfg_t k = 0;    // beat in the row
    int rin = 0, qout = 0, kout = 0;
BEAT:
    for (cfg_t b = 0; b < beats; b++) {
        vec_t a = A[b], x = p[b];
        bool first = k == 0, last = k + 1 == T;
        data_t rr = 0;
        if (first) rr = r[rin++];
        acc_t rnow = first ? (acc_t)rr : rv;
        const cfg_t ki = k & (R - 1);  // k < len <= R: the mask only tells the tool the index stays in the bank
        vacc_t bk = bank[ki];
        acc_t d = 0;
        vacc_t nv = 0;  // every lane is written below; = 0 keeps set_lane from reading an indeterminate value (BAM3)
    LANE:
        for (int l = 0; l < W; l++) {
            d += (acc_t)lane(a, l) * (acc_t)lane(x, l);
            acc_t c = b < T ? (acc_t)0 : lane(bk, l);
            set_lane(nv, l, (acc_t)(c + (acc_t)lane(a, l) * rnow));
        }
        bank[ki] = nv;
        acc_t sum = (first ? (acc_t)0 : acc) + d;
        if (last) q[qout++] = sum;
        if (b + T >= beats) s[kout++] = nv;
        acc = sum;
        rv = rnow;
        k = last ? 0 : k + 1;
    }
}
