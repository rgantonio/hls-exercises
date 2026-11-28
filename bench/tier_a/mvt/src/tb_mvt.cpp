// bench/tier_a/mvt/src/tb_mvt.cpp
// Plays forge's streamers in recipes/mvt/mvt_v6.json's order (mvt.h): packs forge's inputs
// (vectors/<size>/data.h) into beats, y1 again for every row, makes one call, and checks
// every output exactly. The run-time pins come from params.json's "config" (-DCFG_...).
#include <cstdio>
#include "mvt.h"
#include "data.h"

#ifndef DUT
#error "compile with -DDUT=<top> (run_bench.tcl does this)"
#endif
#if !defined(CFG_LOOP_COUNT) || !defined(CFG_LEN)
#error "CFG_LOOP_COUNT and CFG_LEN must be set (bench.py, from params.json's config)"
#endif
#define STR2(x) #x
#define STR(x) STR2(x)

static vec_t s_A[NB], s_y1[NB];  // s_: y1 is also <cmath>'s Bessel function
static data_t s_y2[M];
static acc_t s_x1_in[M], s_x1[M];
static vacc_t s_x2_in[KB], s_x2[KB];

int main() {
    for (int i = 0; i < M; i++) {
        for (int k = 0; k < KB; k++)
            for (int l = 0; l < W; l++) {
                set_lane(s_A[i * KB + k], l, (data_t)IN_A[i][k * W + l]);
                set_lane(s_y1[i * KB + k], l, (data_t)IN_y1[k * W + l]);
            }
        s_y2[i] = (data_t)IN_y2[i];
        s_x1_in[i] = (acc_t)IN_x1[i];
    }
    for (int k = 0; k < KB; k++)
        for (int l = 0; l < W; l++) set_lane(s_x2_in[k], l, (acc_t)IN_x2[k * W + l]);

    DUT(s_A, s_y1, s_y2, s_x1_in, s_x2_in, s_x1, s_x2, (cfg_t)CFG_LOOP_COUNT, (cfg_t)CFG_LEN);

    int bad = 0;
    for (int i = 0; i < M; i++)
        if (s_x1[i] != EXP_x1[i]) {
            if (bad < 3) std::printf("  x1[%d]: got %lld expected %lld\n", i, (long long)s_x1[i], (long long)EXP_x1[i]);
            bad++;
        }
    for (int k = 0; k < KB; k++)
        for (int l = 0; l < W; l++) {
            int j = k * W + l;
            if (lane(s_x2[k], l) != EXP_x2[j]) {
                if (bad < 3)
                    std::printf("  x2[%d]: got %lld expected %lld\n", j, (long long)lane(s_x2[k], l), (long long)EXP_x2[j]);
                bad++;
            }
        }
    std::printf("%s %s M=%d N=%d W=%d loop_count=%u len=%u: %d of %d outputs differ\n", bad ? "FAIL" : "PASS",
                STR(DUT), M, NC, W, (unsigned)CFG_LOOP_COUNT, (unsigned)CFG_LEN, bad, M + NC);
    return bad ? 1 : 0;
}
