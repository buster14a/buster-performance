// #3703: every form c_direct's emitter writes, at each register, size, displacement and immediate that changes its
// bytes, into OBJ; then the label fixups' patch. Bounded to well under the text's capacity (about 600 KB).
static void c_direct_test_emit_forms(FastObj* obj, const uint32_t* syms, uint32_t sym_count)
{
    static const int32_t disps[] = { 0, 1, -1, 127, -128, 128, -129, 0x12345, -0x12345, INT32_MAX, INT32_MIN };
    static const uint32_t sizes[] = { 1, 2, 4, 8 };
    static const int32_t imms[] = { 0, 1, -1, 127, -128, 128, -129, INT32_MAX, INT32_MIN };
    static const uint64_t wide[] = {
        UINT64_C(0),
        UINT64_C(1),
        UINT64_C(0x7fffffff),
        UINT64_C(0x80000000),
        UINT64_C(0xffffffff),
        UINT64_C(0x100000000),
        UINT64_MAX,
        UINT64_C(0xffffffff80000000),
        UINT64_C(0xffffffff7fffffff),
        UINT64_C(0x123456789abcdef0),
    };
    static const uint8_t alu_ops[] = { 0x01u, 0x09u, 0x11u, 0x19u, 0x21u, 0x29u, 0x31u, 0x39u, 0x85u };
    static const uint8_t sse_ops[] = { 0x10u, 0x58u, 0x5cu, 0x59u, 0x5eu };
    static const int64_t addends[] = { 0, 8, -8, INT64_C(0x80000000), -INT64_C(0x80000001) };
    const uint32_t disp_count = (uint32_t)(sizeof(disps) / sizeof(disps[0]));
    const uint32_t imm_count = (uint32_t)(sizeof(imms) / sizeof(imms[0]));
    for (uint32_t r = 0; r < 16u; r += 1)
    {
        for (uint32_t b = 0; b < 16u; b += 1)
        {
            for (uint32_t d = 0; d < disp_count; d += 1)
            {
                for (uint32_t z = 0; z < 4u; z += 1)
                {
                    x86_load(obj, r, b, disps[d], sizes[z], false);
                    x86_load(obj, r, b, disps[d], sizes[z], true);
                    x86_store(obj, b, disps[d], r, sizes[z]);
                }
                x86_lea(obj, r, b, disps[d]);
            }
            x86_mov_rr(obj, false, r, b);
            x86_mov_rr(obj, true, r, b);
            for (uint32_t o = 0; o < sizeof(alu_ops); o += 1)
            {
                x86_alu_rr(obj, false, alu_ops[o], r, b);
                x86_alu_rr(obj, true, alu_ops[o], r, b);
            }
            x86_imul_rr(obj, false, r, b);
            x86_imul_rr(obj, true, r, b);
            x86_imul_rri(obj, false, r, b, 3);
            x86_imul_rri(obj, true, r, b, 1000);
            x86_shld_ri(obj, r, b, 7u);
            x86_shrd_ri(obj, r, b, 9u);
            for (uint32_t from = 1u; from <= 8u; from *= 2u)
            {
                x86_extend(obj, r, b, from, false);
                x86_extend(obj, r, b, from, true);
            }
            for (uint32_t o = 0; o < sizeof(sse_ops); o += 1)
            {
                x86_sse_rr(obj, false, sse_ops[o], r, b);
                x86_sse_rr(obj, true, sse_ops[o], r, b);
            }
            x86_ucomis(obj, false, r, b);
            x86_ucomis(obj, true, r, b);
            x86_cvtss2sd(obj, r, b);
            x86_cvtsd2ss(obj, r, b);
            for (uint32_t w = 0; w < 2u; w += 1)
            {
                x86_cvtsi2fp(obj, false, w != 0, r, b);
                x86_cvtsi2fp(obj, true, w != 0, r, b);
                x86_cvttfp2si(obj, false, w != 0, r, b);
                x86_cvttfp2si(obj, true, w != 0, r, b);
                x86_mov_xmm_gpr(obj, w != 0, true, r, b);
                x86_mov_xmm_gpr(obj, w != 0, false, r, b);
                x86_bsr(obj, w != 0, r, b);
                x86_bsf(obj, w != 0, r, b);
                x86_popcnt(obj, w != 0, r, b);
            }
            if (b != FREG_RSP)
            {
                x86_movsxd_sib4(obj, r, (r + 3u) & 15u, b);
                for (uint32_t scale = 0; scale < 4u; scale += 1)
                {
                    x86_lea_sib(obj, r, (r + 5u) & 15u, b, scale, disps[(r + b + scale) % disp_count]);
                }
            }
        }
        for (uint32_t b = 0; b < 16u; b += 1)
        {
            for (uint32_t d = 0; d < disp_count; d += 1)
            {
                x86_sse_load(obj, false, r, b, disps[d]);
                x86_sse_load(obj, true, r, b, disps[d]);
                x86_sse_store(obj, false, b, disps[d], r);
                x86_sse_store(obj, true, b, disps[d], r);
            }
        }
        for (uint32_t d = 0; d < disp_count; d += 1)
        {
            for (uint32_t z = 0; z < 4u; z += 1)
            {
                for (uint32_t i = 0; i < imm_count; i += 1)
                {
                    x86_store_imm(obj, r, disps[d], imms[i], sizes[z]);
                }
            }
        }
        for (uint32_t w = 0; w < 2u; w += 1)
        {
            for (uint32_t i = 0; i < sizeof(wide) / sizeof(wide[0]); i += 1)
            {
                x86_mov_ri(obj, w != 0, r, wide[i]);
            }
            for (uint32_t ext = 0; ext < 8u; ext += 1)
            {
                for (uint32_t i = 0; i < imm_count; i += 1)
                {
                    x86_alu_ri(obj, w != 0, (uint8_t)ext, r, imms[i]);
                }
                x86_f7(obj, w != 0, (uint8_t)ext, r);
                x86_shift_cl(obj, w != 0, (uint8_t)ext, r);
                x86_shift_ri(obj, w != 0, (uint8_t)ext, r, 1u);
                x86_shift_ri(obj, w != 0, (uint8_t)ext, r, 31u);
                x86_shift_ri(obj, w != 0, (uint8_t)ext, r, 63u);
            }
            x86_bswap(obj, w != 0, r);
        }
        for (uint32_t cc = 0; cc < 16u; cc += 1)
        {
            x86_setcc_zext(obj, cc, r);
        }
        x86_push(obj, r);
        x86_pop(obj, r);
        x86_call_reg(obj, r);
        x86_jmp_reg(obj, r);
        x86_test_r8(obj, r);
        x86_sse_zero(obj, r);
        x86_mem_disp(obj, r, (r * 7u) & 15u, disps[r % disp_count]);
        x86_rex(obj, (r & 1u) != 0, r, (r * 5u) & 15u, (r * 3u) & 15u, (r & 2u) != 0);
        for (uint32_t s = 0; s < sym_count; s += 1)
        {
            for (uint32_t a = 0; a < sizeof(addends) / sizeof(addends[0]); a += 1)
            {
                x86_lea_sym(obj, r, syms[s], addends[a]);
            }
            x86_sse_load_rip(obj, (r & 1u) != 0, r, syms[s], (int64_t)r * 8);
            x86_sse_xor_rip(obj, (r & 1u) == 0, r, syms[s], -(int64_t)r);
            x86_mem_rip(obj, r, syms[s], R_X86_64_PC32, (int64_t)s);
        }
    }
    // The frame's forms (a constant rbp base, which the emitters encode from templates), and a varying base, at every
    // size the templates have and past them.
    for (uint32_t r = 0; r < 16u; r += 1)
    {
        for (uint32_t d = 0; d < disp_count; d += 1)
        {
            for (uint32_t size = 0; size <= 17u; size += 1)
            {
                x86_load(obj, r, FREG_RBP, disps[d], size, false);
                x86_load(obj, r, FREG_RBP, disps[d], size, true);
                x86_store(obj, FREG_RBP, disps[d], r, size);
                x86_load(obj, r, (r + d) & 15u, disps[d], size, (size & 1u) != 0);
                x86_store(obj, (r + d + 3u) & 15u, disps[d], r, size);
            }
            x86_lea(obj, r, FREG_RBP, disps[d]);
        }
    }
    for (uint32_t s = 0; s < sym_count; s += 1)
    {
        x86_call_sym(obj, syms[s]);
    }
    x86_ret(obj);
    x86_leave(obj);
    x86_cdq(obj);
    x86_cqo(obj);
    x86_rep_movsb(obj);
    x86_rep_stosb(obj);
    x86_ud2(obj);
    x86_u8(obj, 0xa5u);
    x86_u16(obj, 0xbeefu);
    x86_u32(obj, 0xdeadbeefu);
    x86_u64(obj, UINT64_C(0x0123456789abcdef));
    // Jumps to labels bound before and after them, patched as a function's end patches them.
    const uint32_t first = fast_label_new(obj);
    fast_label_bind(obj, first);
    const uint32_t later = fast_label_new(obj);
    for (uint32_t cc = 0; cc < 16u; cc += 1)
    {
        x86_jcc_label(obj, cc, (cc & 1u) != 0 ? first : later);
        x86_jmp_label(obj, (cc & 2u) != 0 ? later : first);
    }
    x86_ret(obj);
    fast_label_bind(obj, later);
    fast_obj_patch_func_jumps(obj);
}
