[
('I1','c_tape_expr.c','.kind = TAPE_VALUE_FLAGS, .reg = TAPE_CC_P };\n            args[0].kind = TAPE_VALUE_VOID;','.kind = TAPE_VALUE_FLAGS, .reg = TAPE_CC_P + 1 };\n            args[0].kind = TAPE_VALUE_VOID;'),
('I2','c_tape_expr.c','tape_x_rr(cc, 0x2e | BUSTER_TAPE_X_0F | (cls == TAPE_CLASS_F64 ? BUSTER_TAPE_X_66 : 0u), args->reg, args->reg);','tape_x_rr(cc, 0x2e | BUSTER_TAPE_X_0F, args->reg, args->reg);'),
('I3','c_tape_expr.c','tape_x_rr(cc, 0x2e | BUSTER_TAPE_X_0F | (cls == TAPE_CLASS_F64 ? BUSTER_TAPE_X_66 : 0u), args->reg, args->reg);','tape_x_rr(cc, 0x2e | BUSTER_TAPE_X_0F | BUSTER_TAPE_X_66, args->reg, args->reg);'),
('I4','c_tape_expr.c','                tape_x_x87(cc, 0xdf, 0xe8);','                tape_x_x87(cc, 0xdf, 0xe9);'),
('I5','c_tape_expr.c','                tape_cc_bail(cc, "__builtin_isnan of a value that isn\'t floating");','                (void)0;'),
('I6','c_tape_expr.c','            if (cls == TAPE_CLASS_F32 || cls == TAPE_CLASS_F64)\n            {\n                tape_cc_to_xmm(cc, args, cls);\n                tape_x_rr(cc, 0x2e','            if (cls == TAPE_CLASS_F64)\n            {\n                tape_cc_to_xmm(cc, args, cls);\n                tape_x_rr(cc, 0x2e'),
('I7','c_tape_expr.c','            const uint32_t cls = argc == 1u ? tape_cc_decay(cc, args) : TAPE_CLASS_VOID;\n            if (cls == TAPE_CLASS_F32 || cls == TAPE_CLASS_F64)\n            {\n                tape_cc_to_xmm(cc, args, cls);\n                tape_x_rr(cc, 0x2e','            const uint32_t cls = argc >= 1u ? tape_cc_decay(cc, args) : TAPE_CLASS_VOID;\n            if (cls == TAPE_CLASS_F32 || cls == TAPE_CLASS_F64)\n            {\n                tape_cc_to_xmm(cc, args, cls);\n                tape_x_rr(cc, 0x2e'),
('I8','c_tape_expr.c','    { "__builtin_isnan", TAPE_BUILTIN_ISNAN },\n','    { "__builtin_isnan", TAPE_BUILTIN_ISNAN },\n    { "__builtin_isnanf", TAPE_BUILTIN_ISNAN },\n'),
]
