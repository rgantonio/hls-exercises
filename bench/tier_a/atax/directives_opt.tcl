# bench/tier_a/atax/directives_opt.tcl
# opt: one beat per cycle. BEAT and DRAIN are pipelined at II = 1 and the W lanes of a beat
# are unrolled (LANE, DLANE), so a whole beat goes through every cycle. The ports are set to
# axis by run_bench.tcl from params.json, for every case.
set_directive_pipeline -II 1 "atax/BEAT"
set_directive_unroll "atax/LANE"
set_directive_pipeline -II 1 "atax/DRAIN"
set_directive_unroll "atax/DLANE"
