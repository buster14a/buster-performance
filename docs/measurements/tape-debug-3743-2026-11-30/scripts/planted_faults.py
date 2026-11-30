# Faults planted one at a time in the -g writer: test-tape must fail for each. (file, old, new)
D='src/buster/compiler/c_tape_dwarf.c'
F='src/buster/compiler/c_tape_front.c'
C='src/buster/compiler/c_tape_cc.c'
E='src/buster/compiler/c_tape_expr.c'
T='src/buster/compiler/c_tape_types.c'
M=[
 ("a frame offset 8 off", D, "    uint8_t* const q = tape_dwarf_sleb(p + 2, disp);", "    uint8_t* const q = tape_dwarf_sleb(p + 2, disp + 8);"),
 ("every token's line one more", D, "    return ((uint64_t)cc->line_files[pos] << 32) | cc->lines[pos];", "    return ((uint64_t)cc->line_files[pos] << 32) | (cc->lines[pos] + 1u);"),
 ("a block's end 1000 bytes on", D, "    const uint32_t length = tape_cc_here(cc) - start;\n    memcpy(field, &length, 4);\n    dw->entry[0] = 0;", "    const uint32_t length = tape_cc_here(cc) - start + 1000u;\n    memcpy(field, &length, 4);\n    dw->entry[0] = 0;"),
 ("a declaration's line one more", D, "    return tape_dwarf_uleb(p, (uint32_t)place);\n}", "    return tape_dwarf_uleb(p, (uint32_t)place + 1u);\n}"),
 ("a pointer to a typedef's name is the name's type", D, "            result = tape_dwarf_sugar(cc, TAPE_SUGAR_POINTER, 0, dtype, 0, 0);\n            // (Where the table is full", "            result = dtype;\n            // (Where the table is full"),
 ("no row says where a body starts", D, "            has = _mm512_mask_or_epi64(has, rows & _mm512_movepi64_mask(before), has, _mm512_set1_epi64(0x80));", "            has = _mm512_mask_or_epi64(has, rows & 0, has, _mm512_set1_epi64(0x80));"),
 ("a function's end one byte on", D, "        const uint32_t length = tape_cc_here(cc) - start;\n        memcpy(field, &length, 4);\n        if (dw->entry == field + 8)", "        const uint32_t length = tape_cc_here(cc) - start + 1u;\n        memcpy(field, &length, 4);\n        if (dw->entry == field + 8)"),
 ("a file's number one more", D, "    return __builtin_expect(numbered != 0, 1) ? numbered - 1u : tape_dwarf_file_new(dw, file);", "    return __builtin_expect(numbered != 0, 1) ? numbered : tape_dwarf_file_new(dw, file);"),
 ("no row at a call on a later line", E, "    tape_dwarf_row(cc, ((uint64_t)op->c << 32) | op->b);", "    (void)op;"),
 ("a #line's first block counts the directive's newline", F, "                ends &= ~_bzhi_u64(~UINT64_C(0), before < 64u ? (uint32_t)before : 64u);", "                (void)before;"),
 ("no row at a for's third expression", C, "    // The expression's code is made here, after the body's: its row is where it was written, in the statement's head.\n    tape_dwarf_row_here(cc);", "    // The expression's code is made here, after the body's: its row is where it was written, in the statement's head."),
 ("no row at a switch's dispatch", C, "    tape_dwarf_row(cc, control->place);", "    (void)control->place;"),
 ("an enumerator's value one more", D, "        dw->enumerators[dw->enumerator_count] = (TapeDwarfEnumerator){ .value = value, .ident = ident };", "        dw->enumerators[dw->enumerator_count] = (TapeDwarfEnumerator){ .value = value + 1, .ident = ident };"),
 ("a static object's address 8 on", D, "        uint8_t* const q = tape_dwarf_uleb(p + 2, tape_dwarf_address(cc, symbol, 0));", "        uint8_t* const q = tape_dwarf_uleb(p + 2, tape_dwarf_address(cc, symbol, 8));"),
 ("a window's kept tokens lose their lines", F, "        memmove(tape->lines, tape->lines + from, (uint64_t)kept * 4u);", "        (void)tape->lines;"),
 ("a row replaced where its code is kept", D, "    count -= (uint32_t)((dw->row_addresses[count] == address) & (count != 0));", "    count -= (uint32_t)(count != 0);"),
 ("the rows' eighth of a step lost", D, "        const __mmask8 rows = (__mmask8)_bzhi_u32(0xffu, left < 8u ? left : 8u);", "        const __mmask8 rows = (__mmask8)_bzhi_u32(0xffu, left < 8u ? left : 7u);"),
 ("a line's change of 9 as a special opcode", D, "        const __mmask8 far_line = _mm512_cmpge_epu64_mask(from_base, _mm512_set1_epi64(BUSTER_TAPE_LINE_RANGE));", "        const __mmask8 far_line = _mm512_cmpge_epu64_mask(from_base, _mm512_set1_epi64(BUSTER_TAPE_LINE_RANGE + 1));"),
 ("a macro's tokens at the line after its name's", F, "            front_source_fill(F, hit_line);", "            front_source_fill(F, hit_line + 1u);"),
 ("a typedef's name dropped from a declaration", D, "    uint32_t dtype = sugar != 0 ? sugar : type;\n    if (__builtin_expect(qualifiers != 0, 0))", "    uint32_t dtype = type;\n    if (__builtin_expect(qualifiers != 0, 0))"),
 ("a scope's block never closed", D, "    if (depth < BUSTER_TAPE_DWARF_SCOPES && cc->dwarf->scope_blocks[depth] != 0)\n    {\n        tape_dwarf_block_close(cc, depth);", "    if (depth < BUSTER_TAPE_DWARF_SCOPES && cc->dwarf->scope_blocks[depth] != 0 && depth == 0)\n    {\n        tape_dwarf_block_close(cc, depth);"),
 ("a local in its function's scope, not its block's", D, "        if (depth > 1u && depth < BUSTER_TAPE_DWARF_SCOPES && dw->scope_blocks[depth] == 0)\n        {\n            tape_dwarf_block_open(cc, depth);", "        if (depth > 1000u && depth < BUSTER_TAPE_DWARF_SCOPES && dw->scope_blocks[depth] == 0)\n        {\n            tape_dwarf_block_open(cc, depth);"),
]
