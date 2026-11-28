// bench/tier_a/bicg/src/tb_bicg.cpp
// Plays forge's streamers in recipes/bicg/bicg_v4.json's order (bicg.h): packs forge's inputs
// (vectors/<size>/data.h) into beats, p again for every row, makes one call, and checks every
// output exactly. The run-time pins come from params.json's "config" (-DCFG_...).
#include <cstdio>
#include "bicg.h"
#include "data.h"

#ifndef DUT
#error "compile with -DDUT=<top> (run_bench.tcl does this)"
#endif
#if !defined(CFG_LOOP_COUNT) || !defined(CFG_LEN)
#error "CFG_LOOP_COUNT and CFG_LEN must be set (bench.py, from params.json's config)"
#endif
#define STR2(x) #x
#define STR(x) STR2(x)

static vec_t s_A[NB], s_p[NB];
static data_t s_r[M];
static acc_t s_q[M];
static vacc_t s_s[KB];

int main() {
    for (int i = 0; i < M; i++) {
        for (int k = 0; k < KB; k++)
            for (int l = 0; l < W; l++) {
                set_lane(s_A[i * KB + k], l, (data_t)IN_A[i][k * W + l]);
                set_lane(s_p[i * KB + k], l, (data_t)IN_p[k * W + l]);
            }
        s_r[i] = (data_t)IN_r[i];
    }

    DUT(s_A, s_p, s_r, s_q, s_s, (cfg_t)CFG_LOOP_COUNT, (cfg_t)CFG_LEN);

    int bad = 0;
    for (int i = 0; i < M; i++)
        if (s_q[i] != EXP_q[i]) {
            if (bad < 3) std::printf("  q[%d]: got %lld expected %lld\n", i, (long long)s_q[i], (long long)EXP_q[i]);
            bad++;
        }
    for (int k = 0; k < KB; k++)
        for (int l = 0; l < W; l++) {
            int j = k * W + l;
            if (lane(s_s[k], l) != EXP_s[j]) {
                if (bad < 3)
                    std::printf("  s[%d]: got %lld expected %lld\n", j, (long long)lane(s_s[k], l), (long long)EXP_s[j]);
                bad++;
            }
        }
    std::printf("%s %s M=%d N=%d W=%d loop_count=%u len=%u: %d of %d outputs differ\n", bad ? "FAIL" : "PASS",
                STR(DUT), M, NC, W, (unsigned)CFG_LOOP_COUNT, (unsigned)CFG_LEN, bad, M + NC);
    return bad ? 1 : 0;
}
