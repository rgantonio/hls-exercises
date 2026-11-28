// bench/tier_a/mvt/src/mvt.cpp
// Top for case opt. BEAT walks A's beats, LANE the W lanes of one. Half 1 is a dot product a
// row, started from x1's value; half 2 adds A's beat times the row's y2 into x2's bank, which
// starts from x2's values in the first row and leaves in the last.
#include "mvt.h"

void mvt(const vec_t A[NB], const vec_t y1[NB], const data_t y2[M], const acc_t x1_in[M], const vacc_t x2_in[KB],
         acc_t x1[M], vacc_t x2[KB], cfg_t loop_count, cfg_t len) {
    const cfg_t beats = loop_count, T = len;  // read once per run (ap_vld, run_bench.tcl)
    vacc_t bank[R];
#pragma HLS ARRAY_PARTITION variable = bank complete
    acc_t acc = 0;  // half 1's sum in progress
    acc_t yv = 0;   // the row's y2, at acc_t
    cfg_t k = 0;    // beat in the row
    int row = 0, kin = 0, kout = 0;
BEAT:
    for (cfg_t b = 0; b < beats; b++) {
        vec_t a = A[b], y = y1[b];
        acc_t start = acc;
        if (k == 0) {
            yv = (acc_t)y2[row];
            start = x1_in[row];
        }
        vacc_t cur;
        if (b < T)
            cur = x2_in[kin++];
        else
            cur = bank[k];
        acc_t s = 0;
        vacc_t nv = 0;  // every lane is written below; = 0 keeps set_lane from reading an indeterminate value (BAM3)
    LANE:
        for (int l = 0; l < W; l++) {
            s += (acc_t)lane(a, l) * (acc_t)lane(y, l);
            set_lane(nv, l, (acc_t)((uacc_t)lane(cur, l) + (uacc_t)((acc_t)lane(a, l) * yv)));  // x2 starts anywhere in int32
        }
        bank[k] = nv;
        if (b + T >= beats) x2[kout++] = nv;
        acc_t sum = (acc_t)((uacc_t)start + (uacc_t)s);  // x1 starts anywhere in int32
        if (k + 1 == T) {
            x1[row++] = sum;
            k = 0;
        } else {
            acc = sum;
            k++;
        }
    }
}
