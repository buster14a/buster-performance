[
("now", []),
("no-postfix", [("c_tape_expr.c","    else if (postfix && used && cls == TAPE_CLASS_F80)\n    {\n        tape_cc_f80_postfix(cc, token);\n    }\n","")]),
("no-loadcopy", [("c_tape_expr.c","""    else if (cls == TAPE_CLASS_F80 && (place->kind == TAPE_VALUE_LOCAL || place->kind == TAPE_VALUE_GLOBAL))
    {
        // So is a long double object: an operator reads it and makes its result elsewhere.
        *out = *place;
    }
    else if (cls == TAPE_CLASS_F80)
    {
        // One reached through registers, which the place keeps: a copy of it in the frame.
        tape_x_rm(cc, 0xdb, 5, place, 0);
        tape_cc_f80_pop_temp(cc, out);
    }
""","")]),
("no-number", [("c_tape_expr.c","""                long double value;
                memset(&value, 0, sizeof(value));
                if (cc->data[cc->pos] + 1u >= cc->tape->number_count)
                {
                    tape_cc_bail(cc, "a long double constant without its value");
                }
                else
                {
                    const uint16_t exponent = (uint16_t)number[1].type;
                    memcpy(&value, &number[1].bits, 8);
                    memcpy((uint8_t*)&value + 8, &exponent, 2);
                }
                imm = tape_cc_f80_constant(cc, value);""","""                tape_cc_bail(cc, "a long double constant");""")]),
]
