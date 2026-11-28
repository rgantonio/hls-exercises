// bench/tier_a/gesummv/src/gesummv.cpp
// Top for case opt. BEAT walks the beats, LANE the W lanes of one. Two dot products a row
// share x's beat; alpha * (A x) + beta * (B x) is formed every beat and leaves at the row's
// last. Only the write is in a branch, so Bambu can pipeline the loop.
#include "gesummv.h"

void gesummv(const vec_t A[NB], const vec_t B[NB], const vec_t x[NB], acc_t out[NC], acc_t alpha, acc_t beta,
             cfg_t loop_count, cfg_t len) {
    const cfg_t beats = loop_count, T = len;  // read once per run (ap_vld, run_bench.tcl)
    const acc_t al = alpha, be = beta;
    acc_t sa = 0, sb = 0;  // the row's sums in progress
    cfg_t k = 0;           // beat in the row
    int row = 0;
BEAT:
    for (cfg_t b = 0; b < beats; b++) {
        vec_t a = A[b], bb = B[b], xb = x[b];
        acc_t da = 0, db = 0;
    LANE:
        for (int l = 0; l < W; l++) {
            da += (acc_t)lane(a, l) * (acc_t)lane(xb, l);
            db += (acc_t)lane(bb, l) * (acc_t)lane(xb, l);
        }
        bool first = k == 0, last = k + 1 == T;
        acc_t ta = (first ? (acc_t)0 : sa) + da, tb = (first ? (acc_t)0 : sb) + db;
        acc_t res = (acc_t)((uacc_t)al * (uacc_t)ta + (uacc_t)be * (uacc_t)tb);
        if (last) out[row++] = res;
        sa = ta;
        sb = tb;
        k = last ? 0 : k + 1;
    }
}
