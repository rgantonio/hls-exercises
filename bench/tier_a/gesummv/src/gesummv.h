// bench/tier_a/gesummv/src/gesummv.h
#pragma once
#include <cstdint>

#ifndef DATA_T
#error "DATA_T must be set with -DDATA_T=<type> (bench.py does this)"
#endif
#ifndef SIZE_N
#error "SIZE_N must be set with -DSIZE_N=<n> (bench.py does this)"
#endif
typedef DATA_T data_t;

#include "lanes.h"  // vec_t: one beat of W lanes; cfg_t: a run-time pin

// The size sets the testbench's arrays only (the C side of the axis ports). The hardware
// takes the run's length on the run-time pins.
const int NC = SIZE_N;   // rows and columns of A and B
const int KB = NC / W;   // beats a row
const int NB = NC * KB;  // beats in A, in B and in x
static_assert(NC % W == 0, "the columns must be a multiple of W");

// snax-forge kernels/polybench/gesummv_types.py:  out = alpha * A @ x + beta * B @ x, at forge's
// i8 preset, in the order of recipes/gesummv/gesummv_v3.json (x read once for both products):
//   A, B  row-major, W columns of a row a beat (NB beats each)
//   x     the W elements matching A's and B's beats, streamed again for every row (NB beats)
//   out   one int32 a row, at the row's last beat (N beats)
// alpha and beta are run-time pins at acc_t (forge holds them in a CSR), as are loop_count,
// the beats in the run (N * N / W), and len, the beats a row (N / W). Every product and sum at
// acc_t, wrapping at its width as forge's int32 datapath does.
void gesummv(const vec_t A[NB], const vec_t B[NB], const vec_t x[NB], acc_t out[NC], acc_t alpha, acc_t beta,
             cfg_t loop_count, cfg_t len);
