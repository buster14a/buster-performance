import sys
n=int(sys.argv[1]); p=sys.argv[2]; s=open(p).read()
SUB="(__mmask16)(absolute | (weak_nowhere & ~typed_tls)), reference, _mm512_set1_epi32((int)(uint32_t)base));"
ZERO="(__mmask16)~(without & ~absolute)"
STUBKEEP="(__mmask16)stubbed, reference_of + block);"
M=[
# 0 thread-local offset not taken from the block's end
("_mm512_set1_epi32((int)tls_end));", "_mm512_set1_epi32((int)(tls_end & 0)));"),
# 1 absolute not taken from the base
(SUB, SUB.replace("absolute | (weak_nowhere & ~typed_tls)", "weak_nowhere & ~typed_tls")),
# 2 weak nowhere: 0 in place of 0 - base
(SUB, SUB.replace("(absolute | (weak_nowhere & ~typed_tls))", "absolute")),
# 3 a thread-local weak nowhere gets 0 - base too
(SUB, SUB.replace("(weak_nowhere & ~typed_tls)", "weak_nowhere")),
# 4 a stub's symbol loses the stub's reference
(STUBKEEP, "(__mmask16)(0 & stubbed), reference_of + block);"),
# 5 symbolic lanes stored
("_mm512_mask_storeu_epi32(reference_of + block, (__mmask16)(lanes & ~symbolic), reference);", "_mm512_mask_storeu_epi32(reference_of + block, (__mmask16)lanes, reference);"),
# 6 no absolute bounds
("    if (absolute != 0 && !layout->pie)", "    if (absolute != 0 && !layout->pie && false)"),
# 7 a linker's name gets 0
("(__mmask16)(1u << lane), (int)(uint32_t)value);\n            named", "(__mmask16)(1u << lane), 0 * (int)(uint32_t)value);\n            named"),
# 8 the block's last failing symbol reported
("        const uint32_t first = (uint32_t)__builtin_ctz(undefined | unsupported);", "        const uint32_t first = 31 - (uint32_t)__builtin_clz(undefined | unsupported);"),
# 9 a far absolute passes
("outside |= (uint32_t)_mm512_mask_test_epi64_mask(", "outside |= 0 & (uint32_t)_mm512_mask_test_epi64_mask("),
# 10 an unknown linker name, or a symbol of a source this writer can't place, passes
("        else\n        {\n            unsupported |= 1u << lane;", "        else\n        {\n            unsupported |= 0u << lane;"),
# 11 an IFUNC's stub reads its symbol's slot
("(ifuncs >> lane & 1) != 0 ? (uint32_t)(layout->stub_slot + index) : slot_of[symbol]);", "(ifuncs >> lane & 1) != 0 && false ? (uint32_t)(layout->stub_slot + index) : slot_of[symbol]);"),
# 12 the stubs' own slots forgotten
("executable_bits16(shared->stub_slot_marks, shared->words_per_lane, block) : 0;\n    const uint32_t eligible", "0 * executable_bits16(shared->stub_slot_marks, shared->words_per_lane, block) : 0;\n    const uint32_t eligible"),
# 13 a preemptible definition's slot written
("    const uint32_t eligible = lanes & ~symbolic & ~preempted & ", "    const uint32_t eligible = lanes & ~symbolic & "),
# 14 a weak thread-local defined nowhere isn't a thread-local slot
("        tls |= typed_tls;", "        tls |= 0 & typed_tls;"),
# 15 a library's slot without the block
("(int64_t)layout->tls_block : 0;\n    const uint64_t* far_of", "0 * (int64_t)layout->tls_block : 0;\n    const uint64_t* far_of"),
# 16 far addresses ignored in the mixed block's slots
("executable_slot_value(far_of, symbol, (int32_t)reference_of[symbol]", "executable_slot_value(far_of != 0 ? 0 : far_of, symbol, (int32_t)reference_of[symbol]"),
# 17 the first atoms' classes unshifted
("_mm512_srlv_epi32(head, _mm512_slli_epi32(atoms, 3))", "_mm512_srlv_epi32(head, _mm512_setzero_si512())"),
# 18 the later atoms' classes from the wrong byte
("gathered[1], 1), 24);", "gathered[1], 1), 16);"),
# 19 the past atoms' addresses not gathered
("_mm512_mask_i64gather_epi64(addresses[half], (__mmask8)(past >> (8 * half)), indices, address_of, 8);", "_mm512_mask_i64gather_epi64(addresses[half], (__mmask8)(0 & past >> (8 * half)), indices, address_of, 8);"),
# 20 TBSS not thread-local among the past atoms
("                    _mm512_mask_cmpeq_epi32_mask(past, classes, _mm512_set1_epi32(BUSTER_LINK_CLASS_TBSS));", "                    0;"),
# 21 the relaxed __tls_get_addr not left alone
("    const uint32_t relaxed = relaxed_lane < 16 ? 1u << relaxed_lane : 0;", "    const uint32_t relaxed = relaxed_lane < 16 ? 0u << relaxed_lane : 0;"),
# 22 no symbolic lanes in a mixed block
("        symbolic = dynamic & without & ~absolute;", "        symbolic = 0 & dynamic & without & ~absolute;"),
# 23 no preemptible definitions in atoms in a mixed block
("    uint32_t preempted = dynamic & in_atom;", "    uint32_t preempted = 0 & dynamic & in_atom;"),
# 24 the rare lanes left as they are (names 0, failures pass)
("        rare = sourced & ~absolute & ~weak_nowhere;", "        rare = 0 & sourced & ~absolute & ~weak_nowhere;"),
# 25 the kinds of failure swapped
("(undefined >> first & 1) != 0 ? EXECUTABLE_ERROR_UNDEFINED : EXECUTABLE_ERROR_UNSUPPORTED", "(undefined >> first & 1) == 0 ? EXECUTABLE_ERROR_UNDEFINED : EXECUTABLE_ERROR_UNSUPPORTED"),
# 26 the absolute bounds' lowest only
("highest > absolute_bounds[1] ? highest : absolute_bounds[1];", "highest > absolute_bounds[1] ? absolute_bounds[1] : absolute_bounds[1];"),
# 27 TDATA not thread-local among the past atoms
("        tls_atom |= _mm512_mask_cmpeq_epi32_mask(past, classes, _mm512_set1_epi32(BUSTER_LINK_CLASS_TDATA)) |", "        tls_atom |= "),
# 28 the stubs of a mixed block not written
("    for (uint32_t left = stubbed; left != 0; left &= left - 1)\n    {\n        const uint32_t lane = (uint32_t)__builtin_ctz(left);\n        const SymbolId symbol = block + lane;\n        const uint32_t stub", "    for (uint32_t left = 0 & stubbed; left != 0; left &= left - 1)\n    {\n        const uint32_t lane = (uint32_t)__builtin_ctz(left);\n        const SymbolId symbol = block + lane;\n        const uint32_t stub"),
# 29 a weak symbol's test reads another binding
("_mm_set1_epi8(BUSTER_LINK_SYMBOL_BINDING)), _mm_set1_epi8(BUSTER_LINK_SYMBOL_WEAK));", "_mm_set1_epi8(BUSTER_LINK_SYMBOL_BINDING)), _mm_set1_epi8(BUSTER_LINK_SYMBOL_GLOBAL));"),
# 30 the absolute bounds' highest only
("lowest < absolute_bounds[0] ? lowest : absolute_bounds[0];", "lowest < absolute_bounds[0] ? absolute_bounds[0] : absolute_bounds[0];"),
# 31 the caller's thread-local lanes ignored
("    uint32_t tls_atom = near_tls;", "    uint32_t tls_atom = 0 & near_tls;"),
# 32 no preemptible absolute definitions
("        preempted |= dynamic & absolute;", "        preempted |= 0 & dynamic & absolute;"),
# 33 the absolute lanes zeroed with the others without an atom
(ZERO, "(__mmask16)~without"),
# 34 the near atoms' addresses not gathered
("(__mmask8)(near >> (8 * half)), half_atoms, address_of, 8);", "(__mmask8)(0 & near >> (8 * half)), half_atoms, address_of, 8);"),
# 35 an IFUNC's slot never holds its stub's address
("(~ifuncs | (stubbed & ~stub_slots));", "(~ifuncs | (stubbed & ~stub_slots & 0));"),
# 36 the preemptible definitions' stubs forgotten
("& (ifuncs | preempted) : 0;\n    if (stubbed != 0)", "& ifuncs : 0;\n    if (stubbed != 0)"),
# 37 a thread-local slot gets an address
("    return tls       ? (int64_t)offset + tls_addend", "    return tls && false ? (int64_t)offset + tls_addend"),
# 38 an undefined symbol passes
("            undefined |= 1u << lane;", "            undefined |= 0u << lane;"),
# 39 the past atoms taken for none
("    const __mmask16 past = (__mmask16)(in_atom & ~near);", "    const __mmask16 past = (__mmask16)(0 & in_atom & ~near);"),
# 40 a mixed block's values not added
("_mm512_maskz_loadu_epi64((__mmask8)(lanes >> (8 * half)), value_of + block + 8 * half));\n    }\n    __m512i reference", "_mm512_maskz_loadu_epi64((__mmask8)(0 & lanes >> (8 * half)), value_of + block + 8 * half));\n    }\n    __m512i reference"),
# 41 the linker's names taken for none (each then refused)
("if (source == BUSTER_LINK_SOURCE_LINKER && executable_linker_value(link, layout, symbol, &value))", "if (source == BUSTER_LINK_SOURCE_LINKER && false && executable_linker_value(link, layout, symbol, &value))"),
# 42 an absolute __tls_get_addr refers to nothing
("        absolute = _mm_mask_cmpeq_epi8_mask((__mmask16)without, sources, _mm_set1_epi8(BUSTER_LINK_SOURCE_ABSOLUTE));", "        absolute = _mm_mask_cmpeq_epi8_mask((__mmask16)(without & ~relaxed), sources, _mm_set1_epi8(BUSTER_LINK_SOURCE_ABSOLUTE));"),
# 43 a thread-local __tls_get_addr refers to nothing
(ZERO, "(__mmask16)~((without & ~absolute) | (relaxed & tls_atom))"),
# 44 a block with __tls_get_addr doesn't read its symbols' sources
("    if (without != 0)\n    {\n        const __m128i sources", "    if (without != 0 && relaxed == 0)\n    {\n        const __m128i sources"),
# 45 a mixed block's slot takes lane 0's reference
("executable_slot_value(far_of, symbol, (int32_t)reference_of[symbol],", "executable_slot_value(far_of, symbol, (int32_t)reference_of[block],"),
# 46 a mixed block's stub takes lane 0's reference
("        const uint32_t stub = reference_of[symbol];", "        const uint32_t stub = reference_of[block];"),
# 47 a plain block's slot takes lane 0's reference
("(int64_t)base + (int32_t)reference_of[symbol];", "(int64_t)base + (int32_t)reference_of[block];"),
# 48 a plain block's stub written at lane 0's stub
("executable_write_stub(stub_bytes, layout, reference_of[symbol], slot_of[symbol]);", "executable_write_stub(stub_bytes, layout, reference_of[block], slot_of[symbol]);"),
# 49 the names' slots not written
("            if ((slots >> lane & 1) != 0)", "            if ((slots >> lane & 1) != 0 && false)"),
# 50 the names' references not stored
("_mm512_mask_storeu_epi32(symbols->reference + block, (__mmask16)named, references);", "_mm512_mask_storeu_epi32(symbols->reference + block, (__mmask16)(named & 0), references);"),
# 51 a far absolute alone passes
("    if ((rare | outside) != 0)", "    if (rare != 0)"),
# 52 a dynamic symbol without an atom takes a source's reference
("        const uint32_t sourced = without & ~relaxed & ~dynamic;", "        const uint32_t sourced = without & ~relaxed;"),
# 53 the relaxed symbol takes a source's reference
("        const uint32_t sourced = without & ~relaxed & ~dynamic;", "        const uint32_t sourced = without & ~(relaxed & 0) & ~dynamic;"),
# 54 the sourced symbols taken for the unsourced
("_mm_mask_testn_epi8_mask((__mmask16)sourced, sources, sources);", "_mm_mask_test_epi8_mask((__mmask16)sourced, sources, sources);"),
# 55 the thread-local type's test reads another type
("_mm_and_si128(flags, _mm_set1_epi8(BUSTER_LINK_SYMBOL_TYPE)), _mm_set1_epi8(BUSTER_LINK_SYMBOL_TLS));", "_mm_and_si128(flags, _mm_set1_epi8(BUSTER_LINK_SYMBOL_TYPE)), _mm_set1_epi8(BUSTER_LINK_SYMBOL_IFUNC));"),
# 56 the absolute source's test reads another source
("absolute = _mm_mask_cmpeq_epi8_mask((__mmask16)without, sources, _mm_set1_epi8(BUSTER_LINK_SOURCE_ABSOLUTE));", "absolute = _mm_mask_cmpeq_epi8_mask((__mmask16)without, sources, _mm_set1_epi8(BUSTER_LINK_SOURCE_LINKER));"),
# 57 the range of an absolute symbol counted from the base
("_mm512_set1_epi64((int64_t)(base - 0x80000000ull));", "_mm512_set1_epi64((int64_t)base);"),
# 58 a name's slot takes address 0's value
("executable_slot_value(shared->far_addresses, symbol, (int32_t)(uint32_t)value,", "executable_slot_value(shared->far_addresses, symbol, 0,"),
# 59 a name's thread-local slot in a library without the block
("(int64_t)layout->tls_block : 0;\n                const int64_t slot_value", "0 * (int64_t)layout->tls_block : 0;\n                const int64_t slot_value"),
# 60 the mixed block's body skipped where the block has a rare symbol... the slots of the rare lanes written twice is harmless; the others' not written
("    for (uint32_t left = slotted & ~rare; left != 0; left &= left - 1)", "    for (uint32_t left = slotted & rare; left != 0; left &= left - 1)"),
# 61 the absolute bounds taken with no absolute symbol
("absolute_bounds[0] = lowest <= highest && lowest < absolute_bounds[0]", "absolute_bounds[0] = lowest < absolute_bounds[0]"),
# 62 the tls subtraction for every lane in an atom
("reference = _mm512_mask_sub_epi32(reference, (__mmask16)tls_atom, reference,", "reference = _mm512_mask_sub_epi32(reference, (__mmask16)in_atom, reference,"),
# 63 the absolute symbols too far not refused in the cold call
("    uint32_t unsupported = (uint32_t)(kinds >> 16) & 0xffff;", "    uint32_t unsupported = 0 & (uint32_t)(kinds >> 16) & 0xffff;"),
# 64 the names' slots read from the thread-local lanes
("    const uint32_t slots = (uint32_t)(kinds >> 32) & 0xffff;", "    const uint32_t slots = (uint32_t)(kinds >> 48) & 0xffff;"),
# 65 a thread-local name's slot gets an address
("(kinds >> (48 + lane) & 1) != 0, tls_addend, layout->base);", "false, tls_addend, layout->base);"),
# 66 a block's last lane never rare
("    for (uint32_t left = (uint32_t)kinds & 0xffff; left != 0; left &= left - 1)", "    for (uint32_t left = (uint32_t)kinds & 0x7fff; left != 0; left &= left - 1)"),
# 67 a vector's second row taken for its first
("(uint32_t)((lanes & 0xf0) == 0xf0) << (2 * pair + 1);", "(uint32_t)((lanes & 0xf0) == 0xf0) << (2 * pair);"),
# 68 a row's name of another length matches
("    return equal != 0 && length == row_length ? row : BUSTER_ARRAY_LENGTH(executable_linker_names);", "    return equal != 0 && (length == row_length || true) ? row : BUSTER_ARRAY_LENGTH(executable_linker_names);"),
# 69 a row's first 8 bytes alone compared
("(uint32_t)((lanes & 0x0f) == 0x0f) << (2 * pair)", "(uint32_t)((lanes & 0x01) == 0x01) << (2 * pair)"),
# 70 a name's first 8 bytes alone loaded
("(__mmask32)_bzhi_u64(0xffffffffull, loaded)", "(__mmask32)_bzhi_u64(0xffull, loaded)"),
# 71 the names' slots not passed to the cold call
("(uint64_t)(slotted & rare) << 32", "(uint64_t)(0 & slotted & rare) << 32"),
# 72 the absolute symbols too far not passed to the cold call
("(uint64_t)outside << 16", "(uint64_t)(outside & 0) << 16"),
# 73 the block's thread-local lanes not passed to the cold call
("(uint64_t)(tls & 0xffff) << 48", "(uint64_t)(tls & 0) << 48"),
# 74 the last pair of names never compared
("    for (uint32_t pair = 0; pair < BUSTER_ARRAY_LENGTH(executable_linker_names) / 2; pair += 1)", "    for (uint32_t pair = 0; pair < BUSTER_ARRAY_LENGTH(executable_linker_names) / 2 - 1; pair += 1)"),
]
if n>=len(M): sys.exit(3)
a,b=M[n]
if s.count(a)!=1: sys.exit(2)
open(p,'w').write(s.replace(a,b))
