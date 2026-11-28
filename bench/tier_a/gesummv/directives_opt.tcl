# bench/tier_a/gesummv/directives_opt.tcl
# opt: one beat per cycle. BEAT is pipelined at II = 1 and the W lanes of a beat are
# unrolled, so a whole beat goes through every cycle. The ports are set to axis by
# run_bench.tcl from params.json, for every case.
set_directive_pipeline -II 1 "gesummv/BEAT"
set_directive_unroll "gesummv/LANE"
