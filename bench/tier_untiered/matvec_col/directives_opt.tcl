# bench/tier_untiered/matvec_col/directives_opt.tcl
# opt: one beat per cycle. BEAT is pipelined at II = 1 and the W lanes of a beat are
# unrolled, so all W multiply-adds work in the same cycle. The ports are set to axis by
# run_bench.tcl from params.json, for every case.
set_directive_pipeline -II 1 "matvec_col/BEAT"
set_directive_unroll "matvec_col/LANE"
