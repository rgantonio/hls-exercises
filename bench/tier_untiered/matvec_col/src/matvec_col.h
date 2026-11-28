// bench/tier_untiered/matvec_col/src/matvec_col.h
#pragma once
#include <cstdint>

#ifndef DATA_T
#error "DATA_T must be set with -DDATA_T=<type> (bench.py does this)"
#endif
#ifndef SIZE_M
#error "SIZE_M must be set with -DSIZE_M=<n> (bench.py does this)"
#endif
#ifndef SIZE_N
#error "SIZE_N must be set with -DSIZE_N=<n> (bench.py does this)"
#endif
typedef DATA_T data_t;

#include "lanes.h"  // vec_t, vacc_t: one beat of W lanes; cfg_t: a run-time pin

// The size sets the testbench's arrays only (the C side of the axis ports). The hardware
// takes the run's length on the run-time pins.
const int M = SIZE_M, NC = SIZE_N;  // rows of A (q's length), columns (p's length)
const int NS = M / W;               // strips: W rows of A each
const int NB = NS * NC;             // beats in A and in p
static_assert(M % W == 0, "the rows must be a multiple of W");

// snax-forge kernels/blas/matvec.py:  q[:] = np.sum(A * p, axis=1), the column form
// (recipes/matvec/matvec_v7.json): the W lanes on q's index. A arrives a strip of W rows at a
// time, one column of the strip a beat: lane l of beat s * NC + j is A[s * W + l][j]. p arrives
// one element a beat, p[j] with A's column j, broadcast to the lanes; it is streamed again for
// every strip (snax-forge D112). q leaves one beat of W int32 sums a strip.
// Run-time pins, as forge's Mac: loop_count, the beats in the run (M / W * N), and len, the
// beats per result (N). Each product and sum at acc_t (lanes.h).
void matvec_col(const vec_t A[NB], const data_t p[NB], vacc_t q[NS], cfg_t loop_count, cfg_t len);
