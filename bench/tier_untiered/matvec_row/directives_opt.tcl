# bench/tier_untiered/matvec_row/directives_opt.tcl
# opt: one beat per cycle, as dot's. BEAT is pipelined at II = 1 and the W lanes of a beat
# are unrolled, so all W lanes work in the same cycle. The ports are set to axis by
# run_bench.tcl from params.json, for every case.
set_directive_pipeline -II 1 "matvec_row/BEAT"
set_directive_unroll "matvec_row/LANE"
