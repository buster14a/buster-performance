[
('T1','c_tape_values.c','            tape_cc_gp_evict(cc, TAPE_RAX);\n            tape_cc_gp_take(cc, TAPE_RAX);\n            tape_cc_gp_evict(cc, TAPE_RDX);\n            tape_cc_gp_take(cc, TAPE_RDX);\n            tape_cc_ready(cc, a);','            tape_cc_gp_evict(cc, TAPE_RAX);\n            tape_cc_gp_evict(cc, TAPE_RDX);\n            tape_cc_gp_take(cc, TAPE_RDX);\n            tape_cc_ready(cc, a);'),
('T2','c_tape_values.c','            tape_cc_gp_evict(cc, TAPE_RAX);\n            tape_cc_gp_take(cc, TAPE_RAX);\n            tape_cc_gp_evict(cc, TAPE_RDX);\n            tape_cc_gp_take(cc, TAPE_RDX);\n            tape_cc_ready(cc, a);','            tape_cc_gp_evict(cc, TAPE_RAX);\n            tape_cc_gp_take(cc, TAPE_RAX);\n            tape_cc_gp_evict(cc, TAPE_RDX);\n            tape_cc_ready(cc, a);'),
('T3','c_tape_values.c','            cc->gp_free |= (1u << TAPE_RAX) | (1u << TAPE_RDX);\n','            cc->gp_free |= (1u << TAPE_RAX);\n'),
('T4','c_tape_values.c','        tape_cc_gp_evict(cc, TAPE_RDI);\n        tape_cc_gp_take(cc, TAPE_RDI);\n        tape_cc_gp_evict(cc, TAPE_RSI);','        tape_cc_gp_evict(cc, TAPE_RDI);\n        tape_cc_gp_evict(cc, TAPE_RSI);'),
('T5','c_tape_values.c','        tape_cc_gp_evict(cc, TAPE_RSI);\n        tape_cc_gp_take(cc, TAPE_RSI);\n','        tape_cc_gp_evict(cc, TAPE_RSI);\n'),
('T6','c_tape_values.c','        tape_cc_gp_evict(cc, TAPE_RCX);\n        tape_cc_gp_take(cc, TAPE_RCX);\n        tape_cc_ready(cc, target);','        tape_cc_gp_evict(cc, TAPE_RCX);\n        tape_cc_ready(cc, target);'),
('T7','c_tape_values.c','        cc->gp_free |= (1u << TAPE_RDI) | (1u << TAPE_RSI) | (1u << TAPE_RCX);\n','        cc->gp_free |= (1u << TAPE_RDI) | (1u << TAPE_RSI);\n'),
('T8','c_tape_values.c','        tape_cc_gp_evict(cc, TAPE_RDI);\n        tape_cc_gp_take(cc, TAPE_RDI);\n        tape_cc_gp_evict(cc, TAPE_RCX);','        tape_cc_gp_evict(cc, TAPE_RDI);\n        tape_cc_gp_evict(cc, TAPE_RCX);'),
('T9','c_tape_values.c','        tape_cc_gp_evict(cc, TAPE_RCX);\n        tape_cc_gp_take(cc, TAPE_RCX);\n        tape_cc_gp_evict(cc, TAPE_RAX);','        tape_cc_gp_evict(cc, TAPE_RCX);\n        tape_cc_gp_evict(cc, TAPE_RAX);'),
('T10','c_tape_values.c','        cc->gp_free |= (1u << TAPE_RDI) | (1u << TAPE_RCX);\n','        cc->gp_free |= (1u << TAPE_RDI);\n'),
]
