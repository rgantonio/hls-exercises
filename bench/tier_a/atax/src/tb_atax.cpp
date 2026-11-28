// bench/tier_a/atax/src/tb_atax.cpp
// Plays forge's streamers in recipes/atax/atax_v4.json's order (atax.h): packs forge's inputs
// (vectors/<size>/data.h) into beats, x again for every row, makes one call, and checks every
// output exactly. The run-time pins come from params.json's "config" (-DCFG_...).
#include <cstdio>
#include "atax.h"
#include "data.h"

#ifndef DUT
#error "compile with -DDUT=<top> (run_bench.tcl does this)"
#endif
#if !defined(CFG_LOOP_COUNT) || !defined(CFG_LEN)
#error "CFG_LOOP_COUNT and CFG_LEN must be set (bench.py, from params.json's config)"
#endif
#define STR2(x) #x
#define STR(x) STR2(x)

static vec_t s_A[NB], s_x[NB];
static vacc_t s_y[KB];

int main() {
    for (int i = 0; i < M; i++)
        for (int k = 0; k < KB; k++)
            for (int l = 0; l < W; l++) {
                set_lane(s_A[i * KB + k], l, (data_t)IN_A[i][k * W + l]);
                set_lane(s_x[i * KB + k], l, (data_t)IN_x[k * W + l]);
            }

    DUT(s_A, s_x, s_y, (cfg_t)CFG_LOOP_COUNT, (cfg_t)CFG_LEN);

    int bad = 0;
    for (int k = 0; k < KB; k++)
        for (int l = 0; l < W; l++) {
            int j = k * W + l;
            if (lane(s_y[k], l) != EXP_y[j]) {
                if (bad < 3)
                    std::printf("  y[%d]: got %lld expected %lld\n", j, (long long)lane(s_y[k], l), (long long)EXP_y[j]);
                bad++;
            }
        }
    std::printf("%s %s M=%d N=%d W=%d loop_count=%u len=%u: %d of %d outputs differ\n", bad ? "FAIL" : "PASS",
                STR(DUT), M, NC, W, (unsigned)CFG_LOOP_COUNT, (unsigned)CFG_LEN, bad, NC);
    return bad ? 1 : 0;
}
