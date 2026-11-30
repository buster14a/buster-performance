[
("P1","c_tape_types.c","(f->packed && (offset & (tape_cc_align(cc, type) - 1u)) != 0)","(f->packed && size > 1u)"),
("P2","c_tape_types.c","                    f->align = 1;\n                    f->packed = 1;\n                }","                    f->align = 1;\n                    f->packed = 1;\n                    f->memory = 1;\n                }"),
("P3","c_tape_types.c","(f->packed && (offset & (tape_cc_align(cc, type) - 1u)) != 0)","(false)"),
]
