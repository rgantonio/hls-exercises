// bench/tier_a/gesummv/src/tb_gesummv.cpp
// Plays forge's streamers in recipes/gesummv/gesummv_v3.json's order (gesummv.h): packs forge's
// inputs (vectors/<size>/data.h) into beats, x again for every row, makes one call, and checks
// every output exactly. The run-time pins come from params.json's "config" (-DCFG_...); alpha
// and beta from data.h.
#include <cstdio>
#include "gesummv.h"
#include "data.h"

#ifndef DUT
#error "compile with -DDUT=<top> (run_bench.tcl does this)"
#endif
#if !defined(CFG_LOOP_COUNT) || !defined(CFG_LEN)
#error "CFG_LOOP_COUNT and CFG_LEN must be set (bench.py, from params.json's config)"
#endif
#define STR2(x) #x
#define STR(x) STR2(x)

static vec_t s_A[NB], s_B[NB], s_x[NB];
static acc_t s_out[NC];

int main() {
    for (int i = 0; i < NC; i++)
        for (int k = 0; k < KB; k++)
            for (int l = 0; l < W; l++) {
                set_lane(s_A[i * KB + k], l, (data_t)IN_A[i][k * W + l]);
                set_lane(s_B[i * KB + k], l, (data_t)IN_B[i][k * W + l]);
                set_lane(s_x[i * KB + k], l, (data_t)IN_x[k * W + l]);
            }

    DUT(s_A, s_B, s_x, s_out, (acc_t)IN_alpha[0], (acc_t)IN_beta[0], (cfg_t)CFG_LOOP_COUNT, (cfg_t)CFG_LEN);

    int bad = 0;
    for (int i = 0; i < NC; i++)
        if (s_out[i] != EXP_out[i]) {
            if (bad < 3) std::printf("  out[%d]: got %lld expected %lld\n", i, (long long)s_out[i], (long long)EXP_out[i]);
            bad++;
        }
    std::printf("%s %s N=%d W=%d alpha=%lld beta=%lld loop_count=%u len=%u: %d of %d outputs differ\n",
                bad ? "FAIL" : "PASS", STR(DUT), NC, W, (long long)IN_alpha[0], (long long)IN_beta[0],
                (unsigned)CFG_LOOP_COUNT, (unsigned)CFG_LEN, bad, NC);
    return bad ? 1 : 0;
}
