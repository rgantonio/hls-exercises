// bench/tier_untiered/matvec_row/src/matvec_row.h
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

#include "lanes.h"  // vec_t: one beat of W lanes; cfg_t: a run-time pin

// The size sets the testbench's arrays only (the C side of the axis ports). The hardware
// takes the run's length on the run-time pins.
const int M = SIZE_M, NC = SIZE_N;  // rows of A (q's length), columns (p's length)
const int NR = NC / W;              // beats in a row
const int NB = M * NR;              // beats in A and in p
static_assert(NC % W == 0, "the columns must be a multiple of W");

// snax-forge kernels/blas/matvec.py:  q[:] = np.sum(A * p, axis=1), the row form
// (recipes/matvec/matvec_v3.json): dot's engine with one result a row. A arrives row by row,
// W columns a beat: lane l of beat i * NR + k is A[i][k * W + l]. p arrives W elements a beat
// with A's, streamed again for every row (snax-forge D112). q leaves one int32 a row.
// Run-time pins, as forge's Accumulator: loop_count, the beats in the run (M * N / W), and
// len, the beats per result (N / W). Each product and sum at acc_t (lanes.h).
void matvec_row(const vec_t A[NB], const vec_t p[NB], acc_t q[M], cfg_t loop_count, cfg_t len);
