// bench/tier_untiered/matvec_col/src/tb_matvec_col.cpp
// Plays forge's streamers: packs forge's inputs (vectors/<size>/data.h) into the column
// form's beats (A a strip of W rows at a time, p again for every strip), makes one call, and
// checks every output exactly. The run-time pins come from params.json's "config", which
// bench.py passes to the testbench only (-DCFG_...). DUT is the case's top (run_bench.tcl).
#include <cstdio>
#include "matvec_col.h"
#include "data.h"

#ifndef DUT
#error "compile with -DDUT=<top> (run_bench.tcl does this)"
#endif
#if !defined(CFG_LOOP_COUNT) || !defined(CFG_LEN)
#error "CFG_LOOP_COUNT and CFG_LEN must be set (bench.py, from params.json's config)"
#endif
#define STR2(x) #x
#define STR(x) STR2(x)

static vec_t A[NB];
static data_t p[NB];
static vacc_t q[NS];

int main() {
    for (int s = 0; s < NS; s++)
        for (int j = 0; j < NC; j++) {
            for (int l = 0; l < W; l++) set_lane(A[s * NC + j], l, (data_t)IN_A[s * W + l][j]);
            p[s * NC + j] = (data_t)IN_p[j];
        }

    DUT(A, p, q, (cfg_t)CFG_LOOP_COUNT, (cfg_t)CFG_LEN);

    int bad = 0;
    for (int s = 0; s < NS; s++)
        for (int l = 0; l < W; l++) {
            int i = s * W + l;
            if (lane(q[s], l) != EXP_q[i]) {
                if (bad < 3)
                    std::printf("  q[%d]: got %lld expected %lld\n", i, (long long)lane(q[s], l), (long long)EXP_q[i]);
                bad++;
            }
        }
    std::printf("%s %s M=%d N=%d W=%d loop_count=%u len=%u: %d of %d outputs differ\n", bad ? "FAIL" : "PASS",
                STR(DUT), M, NC, W, (unsigned)CFG_LOOP_COUNT, (unsigned)CFG_LEN, bad, M);
    return bad ? 1 : 0;
}
