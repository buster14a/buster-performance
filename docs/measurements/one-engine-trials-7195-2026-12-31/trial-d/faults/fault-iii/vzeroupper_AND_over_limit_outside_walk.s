.section .text.wf_opt_b1,"ax",@progbits
.type wf_sink_walk_expr, @function
wf_sink_walk_expr:
    nop
    .skip wf_sink_walk_expr + 16 - ., 0x90
.size wf_sink_walk_expr, 16
.skip 24544 - 16, 0x90

.section .text.wf_hot_be_walk,"ax",@progbits
.type wf_lower_function_body_fast, @function
wf_lower_function_body_fast:
    vzeroupper
    .skip wf_lower_function_body_fast + 33 - ., 0x90
.size wf_lower_function_body_fast, 33
