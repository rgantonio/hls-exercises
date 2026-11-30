// bench/tier_untiered/matvec_row/src/tb_matvec_row.cpp
// Plays forge's streamers: packs forge's inputs (vectors/<size>/data.h) into the row form's
// beats (A row by row, p again for every row), makes one call, and checks every output
// exactly. The run-time pins come from params.json's "config", which bench.py passes to the
// testbench only (-DCFG_...). DUT is the case's top (run_bench.tcl).
#include <cstdio>
#include "matvec_row.h"
#include "data.h"

#ifndef DUT
#error "compile with -DDUT=<top> (run_bench.tcl does this)"
#endif
#if !defined(CFG_LOOP_COUNT) || !defined(CFG_LEN)
#error "CFG_LOOP_COUNT and CFG_LEN must be set (bench.py, from params.json's config)"
#endif
#define STR2(x) #x
#define STR(x) STR2(x)

static vec_t A[NB], p[NB];
static acc_t q[M];

int main() {
    for (int i = 0; i < M; i++)
        for (int k = 0; k < NR; k++)
            for (int l = 0; l < W; l++) {
                set_lane(A[i * NR + k], l, (data_t)IN_A[i][k * W + l]);
                set_lane(p[i * NR + k], l, (data_t)IN_p[k * W + l]);
            }

    DUT(A, p, q, (cfg_t)CFG_LOOP_COUNT, (cfg_t)CFG_LEN);

    int bad = 0;
    for (int i = 0; i < M; i++)
        if (q[i] != EXP_q[i]) {
            if (bad < 3) std::printf("  q[%d]: got %lld expected %lld\n", i, (long long)q[i], (long long)EXP_q[i]);
            bad++;
        }
    std::printf("%s %s M=%d N=%d W=%d loop_count=%u len=%u: %d of %d outputs differ\n", bad ? "FAIL" : "PASS",
                STR(DUT), M, NC, W, (unsigned)CFG_LOOP_COUNT, (unsigned)CFG_LEN, bad, M);
    return bad ? 1 : 0;
}
