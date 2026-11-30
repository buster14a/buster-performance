[
("incdec-cold-packed", [
  ("c_tape_expr.c","static __attribute__((noinline)) void tape_cc_incdec_other(TapeCC* cc, uint32_t token, bool postfix, bool used)\n{\n    TapeValue* const place = cc->vtop;","static __attribute__((noinline, cold)) void tape_cc_incdec_other(TapeCC* cc, uint32_t how)\n{\n    const uint32_t token = how & 0xffu;\n    const bool postfix = (how & 0x100u) != 0;\n    const bool used = (how & 0x200u) != 0;\n    TapeValue* const place = cc->vtop;"),
  ("c_tape_expr.c","        tape_cc_incdec_other(cc, token, postfix, used);","        tape_cc_incdec_other(cc, token | (postfix ? 0x100u : 0u) | (used ? 0x200u : 0u));")]),
("incdec-cold-tail", [
  ("c_tape_expr.c","static __attribute__((noinline)) void tape_cc_incdec_other(TapeCC* cc, uint32_t token, bool postfix, bool used)","static __attribute__((noinline, cold)) void tape_cc_incdec_other(TapeCC* cc, uint32_t token, bool postfix, bool used)"),
  ("c_tape_expr.c","    tape_cc_ready(cc, place);\n    if (((BUSTER_TAPE_KINDS_MEMORY >> place->kind) & 1u) == 0 || !(tape_class_in(cls, BUSTER_TAPE_CLASSES_SCALAR) || cls == TAPE_CLASS_BITFIELD))\n    {\n        tape_cc_incdec_other(cc, token, postfix, used);\n    }\n    else if (postfix && used)","    tape_cc_ready(cc, place);\n    if (((BUSTER_TAPE_KINDS_MEMORY >> place->kind) & 1u) == 0 || !(tape_class_in(cls, BUSTER_TAPE_CLASSES_SCALAR) || cls == TAPE_CLASS_BITFIELD))\n    {\n        tape_cc_incdec_other(cc, token, postfix, used);\n        return;\n    }\n    if (postfix && used)")]),
]
