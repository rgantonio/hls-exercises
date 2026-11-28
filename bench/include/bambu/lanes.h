// bench/include/bambu/lanes.h
// The Bambu side's lanes.h, used by bench/bench.py for every Bambu case (tool "bambu" in
// params.json); bench/include/lanes.h stays the Vitis side's. bench.py puts this folder, not
// bench/include, on Bambu's include path, so the kernels' #include "lanes.h" finds it. Same
// names as bench/include/lanes.h: vec_t, vacc_t, acc_t, cfg_t, lane, set_lane. Found in BAM1's probe rounds
// (notes/bambu_probe.md, R0 to R0c).
//
// No HLS pragmas in this header: with any HLS pragma in an included header, Bambu 2024.10
// rejects the interface pragmas above the top with "Unassociated HLS pragma" (R0). The
// accessors are plain `inline`.
//
// vec_t (an input beat) is data_t at W = 1 and one ac_int<EI*W, false> above, EI the bits of
// data_t, so a beat is one value and one transfer on an axis port, as Vitis's DataPack (one
// ap_uint<EI*W>). vacc_t (an output beat) is the same over acc_t (EO bits a lane): params.json's
// acc_dtype, else data_t (HCMP1, X118: int8 in, int32 out). A struct of W lanes would not do:
// Bambu splits a struct into its fields, giving 64-bit ports and one lane per transfer (R0b).
// Lane i of a WB-bit beat is bits [i*WB/W, (i+1)*WB/W - 1], lane 0 in the low bits, as hlslib's
// DataPack.
//
// The lane count comes as -DBAMBU_LANES=<lanes>, never -DW=<lanes>, and this header includes
// ac_int.h first and then defines W from it. Bambu's ac_int.h stops with "One or more of the
// following is defined: W, I, S, W2, I2, S2" when W is a macro, and Bambu's generated
// co-simulation files (HLS_output/simulation/mdpi_wrapper.cpp, generated_tb.c) include
// ac_int.h directly, compiled with the command's -D flags, so a -DW on the command line
// breaks them whatever this header does (R0c). The kernel sources stay unchanged: their
// headers and testbenches use W only after including lanes.h.
#pragma once
#include <cstdint>
#include <type_traits>

#ifdef W
#error "bench/include/bambu/lanes.h takes the lane count as -DBAMBU_LANES=<lanes>, not -DW (Bambu's co-simulation files include ac_int.h with the command's -D flags)"
#endif
#ifndef BAMBU_LANES
#error "BAMBU_LANES must be set with -DBAMBU_LANES=<lanes> (bench.py does this for Bambu cases)"
#endif
#ifndef DATA_T
#error "DATA_T must be set with -DDATA_T=<type> (bench.py does this)"
#endif

#include <ac_int.h>
#define W BAMBU_LANES

// Bambu's co-simulation wrapper (HLS_output/simulation/mdpi_wrapper.cpp) includes the
// header that declares the top's argument types on its own, without vecadd.h, so data_t is
// declared here too. vecadd.h declares it the same way first; repeating a typedef of the
// same type is legal C++.
typedef DATA_T data_t;

// The type outputs and operations run at, as bench/include/lanes.h (bench.py and bambu.py pass
// -DACC_T from params.json's acc_dtype).
#ifdef ACC_T
typedef ACC_T acc_t;
#else
typedef data_t acc_t;
#endif
// acc_t's unsigned twin: a product or sum that may leave acc_t's range is formed in it and cast
// back, so it wraps at acc_t's width as forge's datapath does (signed overflow is undefined in
// C++; g++ -fsanitize=undefined reports it).
typedef typename std::make_unsigned<acc_t>::type uacc_t;

// A run-time configuration pin, as in the original.
typedef uint32_t cfg_t;

template <typename T>
inline T lane(const T &v, int) {
    return v;
}
template <typename T>
inline void set_lane(T &v, int, T x) {
    v = x;
}

#if W > 1
typedef ac_int<8 * sizeof(data_t) * W, false> vec_t;   // one input beat
typedef ac_int<8 * sizeof(acc_t) * W, false> vacc_t;   // one output beat

// A lane of a WB-bit beat is WB / W bits: data_t for an input beat, acc_t for an output beat.
template <bool C, typename A, typename B>
struct lanes_pick { typedef A type; };
template <typename A, typename B>
struct lanes_pick<false, A, B> { typedef B type; };

// WB, not W: W is a macro here.
template <int WB>
inline typename lanes_pick<WB == 8 * (int)sizeof(data_t) * W, data_t, acc_t>::type
lane(const ac_int<WB, false> &v, int i) {
    typedef typename lanes_pick<WB == 8 * (int)sizeof(data_t) * W, data_t, acc_t>::type T;
    return (T)v.template slc<WB / W>((WB / W) * i).to_uint64();
}
template <int WB, typename T>
inline void set_lane(ac_int<WB, false> &v, int i, T x) {
    v.set_slc((WB / W) * i, ac_int<WB / W, false>((unsigned long long)x));
}
#else
typedef data_t vec_t;
typedef acc_t vacc_t;
#endif
