// bench/tier_a/mvt/src/mvt.h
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
// takes the run's length on the run-time pins and holds NMAX sums for x2.
const int M = SIZE_M, NC = SIZE_N;  // rows and columns of A
const int KB = NC / W;              // beats a row
const int NB = M * KB;              // beats in A and in y1
const int NMAX = 64;                // x2's sums the hardware holds, as forge's R x W bank
const int R = NMAX / W;             // bank rows: beats a row at most
static_assert(NC % W == 0, "the columns must be a multiple of W");
static_assert((R & (R - 1)) == 0, "R must be a power of 2: the bank index is masked to R - 1");
static_assert(NC <= NMAX, "x2 must fit the bank");

// snax-forge kernels/polybench/mvt_types.py:  x1 += A @ y1; x2 += A.T @ y2, at forge's i8
// preset, in the order of recipes/mvt/mvt_v6.json (one pass over A):
//   A      row-major, W columns of a row a beat (NB beats)
//   y1     the W elements matching A's beat, streamed again for every row (NB beats)
//   y2     one element a row, at the row's first beat, held for the row (M beats)
//   x1_in  x1's start value, one a row, at the row's first beat (M beats)
//   x2_in  x2's start values, one beat of W a column block, in the first row (KB beats)
//   x1     one sum a row, at the row's last beat (M beats)
//   x2     one beat of W sums a column block, in the last row (KB beats)
// x2's sums are held in a bank of R beats of W between rows. Run-time pins: loop_count, the
// beats in the run (M * N / W), and len, the beats a row (N / W, at most R).
void mvt(const vec_t A[NB], const vec_t y1[NB], const data_t y2[M], const acc_t x1_in[M], const vacc_t x2_in[KB],
         acc_t x1[M], vacc_t x2[KB], cfg_t loop_count, cfg_t len);
