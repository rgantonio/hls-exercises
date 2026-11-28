// bench/tier_a/atax/src/atax.h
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
// takes the run's length on the run-time pins and holds NMAX sums for y and one row of A.
const int M = SIZE_M, NC = SIZE_N;  // rows and columns of A
const int KB = NC / W;              // beats a row
const int NB = M * KB;              // beats in A and in x
const int NMAX = 64;                // y's sums the hardware holds, as forge's R x W bank
const int R = NMAX / W;             // bank rows: beats a row at most
static_assert(NC % W == 0, "the columns must be a multiple of W");
static_assert((R & (R - 1)) == 0, "R must be a power of 2: the bank index is masked to R - 1");
static_assert(NC <= NMAX, "y and a row of A must fit the bank and the buffer");

// snax-forge kernels/polybench/atax_types.py:  y = A.T @ (A @ x), at forge's i8 preset, in the
// order of recipes/atax/atax_v4.json (one pass over A):
//   A  row-major, W columns of a row a beat (NB beats)
//   x  the W elements matching A's beat, streamed again for every row (NB beats)
//   y  one beat of W sums a column block, after the last row (KB beats)
// t[i] = A[i] . x is known only at row i's last beat, so the row's beats wait in a buffer of R
// beats (forge's ring buffer of D beats, D >= N / W) and are added, times t[i], into y's bank
// of R beats of W while the next row arrives; the last row's are added after A's last beat.
// t is in no memory. Run-time pins: loop_count, A's beats (M * N / W), and len, the beats a
// row (N / W, at most R); the run takes loop_count + len beats.
void atax(const vec_t A[NB], const vec_t x[NB], vacc_t y[KB], cfg_t loop_count, cfg_t len);
