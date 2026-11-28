// bench/tier_done/vecadd/src/vecadd.h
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

// N sizes the testbench's arrays only (the C side of the axis ports). The hardware
// takes the run's length on the loop_count pin; bench.py checks that every size's
// Verilog is the same (rtl_same in results/hls_cycles.csv).
const int N = SIZE_N;
const int NB = N / W;  // beats per array
static_assert(N % W == 0, "N must be a multiple of W");

// NPBench / snax-forge kernels/polybench/vecadd.py:  C[:] = A + B
// Every array is one axis port of W-lane beats, read or written once, in order.
// loop_count: beats in the run (N / W), forge's loopCount.
// C's lanes are acc_t: each lane's sum at the outputs' type (lanes.h).
void vecadd(const vec_t A[NB], const vec_t B[NB], vacc_t C[NB], cfg_t loop_count);

// Case 3 top, generated into dace/w<W>/vecadd_dace.cpp by bench/gen/gen_dace.py.
void vecadd_dace(const vec_t A[NB], const vec_t B[NB], vec_t C[NB], cfg_t loop_count);
