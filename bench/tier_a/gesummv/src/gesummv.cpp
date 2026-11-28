// bench/tier_a/gesummv/src/gesummv.cpp
// Top for case opt. BEAT walks the beats, LANE the W lanes of one. Two dot products a row
// share x's beat; each beat adds alpha * (A's part) + beta * (B's part) to the row's result,
// which leaves at the row's last beat. Only the write is in a branch, so Bambu can pipeline it.
#include "gesummv.h"

void gesummv(const vec_t A[NB], const vec_t B[NB], const vec_t x[NB], acc_t out[NC], acc_t alpha, acc_t beta,
             cfg_t loop_count, cfg_t len) {
    const cfg_t beats = loop_count, T = len;  // read once per run (ap_vld, run_bench.tcl)
    const acc_t al = alpha, be = beta;
    acc_t sr = 0;  // the row's result in progress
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
        // alpha (A x) + beta (B x) = sum over the row's beats of alpha da + beta db, at acc_t's
        // wrap-around: the beat's term is formed every beat, so only the write is left in the branch
        uacc_t term = (uacc_t)al * (uacc_t)da + (uacc_t)be * (uacc_t)db;
        acc_t res = (acc_t)((first ? (uacc_t)0 : (uacc_t)sr) + term);
        if (last) out[row++] = res;
        sr = res;
        k = last ? 0 : k + 1;
    }
}
