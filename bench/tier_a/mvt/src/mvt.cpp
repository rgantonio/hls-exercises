// bench/tier_a/mvt/src/mvt.cpp
// Top for case opt. BEAT walks A's beats, LANE the W lanes of one. Half 1 is a dot product a
// row, started from x1's value; half 2 adds A's beat times the row's y2 into x2's bank, which
// starts from x2's values in the first row and leaves in the last. Everything is computed
// every beat; only the reads and writes of the per-row streams and of x2 are in branches, and
// the choice between x2's start value and the bank is a select after both are read.
#include "mvt.h"

void mvt(const vec_t A[NB], const vec_t y1[NB], const data_t y2[M], const acc_t x1_in[M], const vacc_t x2_in[KB],
         acc_t x1[M], vacc_t x2[KB], cfg_t loop_count, cfg_t len) {
    const cfg_t beats = loop_count, T = len;  // read once per run (ap_vld, run_bench.tcl)
    vacc_t bank[R];
#pragma HLS ARRAY_PARTITION variable = bank complete
    acc_t acc = 0;  // half 1's sum in progress
    acc_t yv = 0;   // the row's y2, at acc_t
    cfg_t k = 0;    // beat in the row
    int rin = 0, kin = 0, rout = 0, kout = 0;
BEAT:
    for (cfg_t b = 0; b < beats; b++) {
        vec_t a = A[b], y = y1[b];
        bool first = k == 0, last = k + 1 == T, row0 = b < T;
        data_t y2r = 0;
        acc_t seed1 = 0;
        if (first) {
            y2r = y2[rin];
            seed1 = x1_in[rin];
            rin++;
        }
        vacc_t seed2 = 0;
        if (row0) seed2 = x2_in[kin++];
        acc_t ynow = first ? (acc_t)y2r : yv;
        const cfg_t ki = k & (R - 1);  // k < len <= R: the mask only tells the tool the index stays in the bank
        vacc_t bk = bank[ki];
        vacc_t cur = row0 ? seed2 : bk;
        acc_t s = 0;
        vacc_t nv = 0;  // every lane is written below; = 0 keeps set_lane from reading an indeterminate value (BAM3)
    LANE:
        for (int l = 0; l < W; l++) {
            s += (acc_t)lane(a, l) * (acc_t)lane(y, l);
            set_lane(nv, l, (acc_t)((uacc_t)lane(cur, l) + (uacc_t)((acc_t)lane(a, l) * ynow)));  // x2 starts anywhere in int32
        }
        bank[ki] = nv;
        acc_t sum = (acc_t)((uacc_t)(first ? seed1 : acc) + (uacc_t)s);  // x1 starts anywhere in int32
        if (last) x1[rout++] = sum;
        if (b + T >= beats) x2[kout++] = nv;
        acc = sum;
        yv = ynow;
        k = last ? 0 : k + 1;
    }
}
