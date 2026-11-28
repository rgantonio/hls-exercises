// bench/tier_a/bicg/src/bicg.h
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
// takes the run's length on the run-time pins and holds NMAX sums for s.
const int M = SIZE_M, NC = SIZE_N;  // rows and columns of A
const int KB = NC / W;              // beats a row
const int NB = M * KB;              // beats in A and in p
const int NMAX = 64;                // s's sums the hardware holds, as forge's R x W bank
const int R = NMAX / W;             // bank rows: beats a row at most
static_assert(NC % W == 0, "the columns must be a multiple of W");
static_assert((R & (R - 1)) == 0, "R must be a power of 2: the bank index is masked to R - 1");
static_assert(NC <= NMAX, "s must fit the bank");

// snax-forge kernels/polybench/bicg_types.py:  q = A @ p; s = A.T @ r, at forge's i8 preset, in
// the order of recipes/bicg/bicg_v4.json (one pass over A):
//   A  row-major, W columns of a row a beat (NB beats)
//   p  the W elements matching A's beat, streamed again for every row (NB beats)
//   r  one element a row, at the row's first beat, held for the row (M beats)
//   q  one sum a row, at the row's last beat (M beats)
//   s  one beat of W sums a column block, in the last row (KB beats)
// s's sums are held in a bank of R beats of W between rows, from zero. Run-time pins:
// loop_count, the beats in the run (M * N / W), and len, the beats a row (N / W, at most R).
void bicg(const vec_t A[NB], const vec_t p[NB], const data_t r[M], acc_t q[M], vacc_t s[KB], cfg_t loop_count,
          cfg_t len);
