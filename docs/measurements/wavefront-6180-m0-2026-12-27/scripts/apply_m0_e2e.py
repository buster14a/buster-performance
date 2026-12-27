#!/usr/bin/env python3
"""Throwaway Hold 4 genuine two-copy end-to-end full-quality lossless -g patcher for #6180 M0.
Produces TWO cleanly separated compilation directories:
  - plain_dir: 100% unmodified engine (.text.wf_hot_* / .text.wf_warm_* / .text.wf_cold* byte-identical!),
               with ONLY a tiny baseline-x86-64 argv `-g` check in cc_start.c branching to wf_cc_dbg_start_engine.
  - dbg_dir:   Full debug copy (all winning Hold 2B + Hold 3B components + M5 .eh_frame), with sections placed
               strictly behind plain_dir in .text.wf_dbg_* and sharing plain_dir's fast libc & trampoline.
Compile-time defines controlling variants:
  -DM0_MOP_MODE=1 (2A inline) or 2 (2B sparse pos_log)
  -DM0_FRESH_MAP=0 (direct writev on new) or 1 (allow_fresh=true MAP_SHARED on new)
  -DM0_PACK_LB=-1 -DM0_PACK_LR=8
  -DM0_SCALE_161K=0 (live rows) or 1 (scaled to full Clang 161.6K rows)
NEVER committed to buster/main before owner decision.
"""
import os
import shutil
import sys

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))


def patch_file(path, replacements):
    with open(path, 'r') as f:
        text = f.read()
    for item in replacements:
        if len(item) == 4:
            desc, old, new, exp = item
        else:
            desc, old, new = item
            exp = 1
        if old not in text:
            raise RuntimeError(f'{path}: anchor NOT FOUND for [{desc}]:\n{old[:200]}')
        cnt = text.count(old)
        if exp != 0 and cnt != exp:
            raise RuntimeError(f'{path}: anchor matched {cnt} times (want {exp}) for [{desc}]')
        text = text.replace(old, new) if exp == 0 else text.replace(old, new, exp)
    with open(path, 'w') as f:
        f.write(text)


def patch_plain_dispatch(plain_root):
    """Touches ONLY cc_start.c (baseline startup outside .text.wf_*): dispatches -g to wf_cc_dbg_start_engine."""
    cc_start = os.path.join(plain_root, 'src', 'buster', 'app', 'cc_start.c')
    patch_file(cc_start, [
        ('declare dbg start engine',
         'static int wf_cc_main(int argc, char** argv);\n',
         'static int wf_cc_main(int argc, char** argv);\n'
         'extern void wf_cc_dbg_start_engine(uintptr_t* entry_sp) __attribute__((noreturn));\n'
         'void wf_cc_bind_late_libc(uintptr_t* entry_sp);\n'),
        ('expose bind late libc',
         '__attribute__((noreturn, noinline, used)) static void wf_cc_start_engine(uintptr_t* entry_sp)\n{\n'
         '    wf_cc_entry_sp = entry_sp;\n'
         '    wf_libc_late = true;\n'
         '    wf_libc_late_init = wf_cc_start_glibc;\n',
         'BUSTER_HOST_BASELINE void wf_cc_bind_late_libc(uintptr_t* entry_sp)\n{\n'
         '    wf_cc_entry_sp = entry_sp;\n'
         '    wf_libc_late = true;\n'
         '    wf_libc_late_init = wf_cc_start_glibc;\n'
         '}\n'
         '__attribute__((noreturn, noinline, used)) static void wf_cc_start_engine(uintptr_t* entry_sp)\n{\n'
         '    wf_cc_entry_sp = entry_sp;\n'
         '    wf_libc_late = true;\n'
         '    wf_libc_late_init = wf_cc_start_glibc;\n'),
        ('check -g in wf_cc_start_c',
         '    return entry_sp;\n}\n\n// glibc\'s start-up',
         '    int want_dbg = 0;\n'
         '    const int ac = (int)entry_sp[0];\n'
         '    char** const av = (char**)(entry_sp + 1);\n'
         '    for (int i = 1; i < ac; i += 1)\n'
         '    {\n'
         '        const char* const a = av[i];\n'
         '        if (a[0] == \'-\' && a[1] == \'g\' && (a[2] == \'\\0\' || a[2] == \'1\' || a[2] == \'2\' || a[2] == \'3\'))\n'
         '        {\n'
         '            want_dbg = (a[2] != \'0\');\n'
         '        }\n'
         '        else if (a[0] == \'-\' && (a[1] == \'o\' || a[1] == \'I\' || a[1] == \'D\' || a[1] == \'U\') && a[2] == \'\\0\' && i + 1 < ac)\n'
         '        {\n'
         '            i += 1;\n'
         '        }\n'
         '    }\n'
         '    return (uintptr_t*)((uintptr_t)entry_sp | (uintptr_t)want_dbg);\n'
         '}\n\n// glibc\'s start-up'),
        ('branch on bit0 in wf_cc_start',
         '            "call wf_cc_start_c\\n"\n'
         '            "movq %rax, %rdi\\n"\n'
         '            "call wf_cc_start_engine\\n"\n',
         '            "call wf_cc_start_c\\n"\n'
         '            "testb $1, %al\\n"\n'
         '            "jnz 1f\\n"\n'
         '            "movq %rax, %rdi\\n"\n'
         '            "call wf_cc_start_engine\\n"\n'
         '            "1:\\n"\n'
         '            "andq $-2, %rax\\n"\n'
         '            "movq %rax, %rdi\\n"\n'
         '            "call wf_cc_dbg_start_engine\\n"\n'),
    ])


def patch_dbg_copy(dbg_root, fresh_map):
    cdir = os.path.join(dbg_root, 'src', 'buster', 'compiler')
    adir = os.path.join(dbg_root, 'src', 'buster', 'app')

    # Copy our real Hold 4 debug header & C implementation into compiler/
    shutil.copyfile(os.path.join(SCRIPT_DIR, 'm0_e2e_dbg.h'), os.path.join(cdir, 'm0_e2e_dbg.h'))
    shutil.copyfile(os.path.join(SCRIPT_DIR, 'm0_e2e_dbg.c'), os.path.join(cdir, 'm0_e2e_dbg.c'))

    # 1. Apply M5 full-instruction .eh_frame into encode.c
    sys.path.insert(0, SCRIPT_DIR)
    import apply_m5_eh
    apply_m5_eh.patch_encode(os.path.join(cdir, 'encode.c'))

    # 2. Move ALL debug-copy sections strictly behind plain_dir (.text.wf_dbg_* / .rodata.wf_dbg_*)
    for fn in ('engine.h', 'encode.c', 'lower.c', 'lower_walk_body.c', 'lower_walk_expr.c', 'lower_always_inline.c'):
        fp = os.path.join(cdir, fn)
        if not os.path.exists(fp):
            continue
        with open(fp, 'r') as f:
            s = f.read()
        s = s.replace('".text.wf_', '".text.wf_dbg_')
        s = s.replace('".rodata.wf_', '".rodata.wf_dbg_')
        with open(fp, 'w') as f:
            f.write(s)

    # 3. Strip duplicate external symbols from dbg_dir's cc.c / cc_start.c and expose wf_cc_dbg_start_engine
    patch_file(os.path.join(adir, 'cc_start.c'), [
        ('replace cc_start for dbg copy',
         '__attribute__((used)) static uintptr_t* wf_cc_entry_sp;',
         'extern void wf_cc_bind_late_libc(uintptr_t* entry_sp);\n'
         'static uintptr_t* wf_cc_entry_sp;\n'
         '__attribute__((noreturn, noinline, used, section(".text.wf_dbg_cold"))) void wf_cc_dbg_start_engine(uintptr_t* entry_sp)\n'
         '{\n'
         '    wf_cc_entry_sp = entry_sp;\n'
         '    wf_cc_bind_late_libc(entry_sp);\n'
         '    const int code = wf_cc_main((int)entry_sp[0], (char**)(entry_sp + 1));\n'
         '    if (wf_libc_late) wf_sys_exit(code);\n'
         '    exit(code);\n'
         '}\n'
         '#if 0\n'
         '__attribute__((used)) static uintptr_t* wf_cc_entry_sp_unused;'),
    ])
    with open(os.path.join(adir, 'cc_start.c'), 'a') as f:
        f.write('\n#endif\n')

    cc_hunks = [
        ('remove wrap dupes in dbg cc.c',
         'void __wrap___register_frame_info(const void* begin, void* object);\n'
         'void* __wrap___deregister_frame_info(const void* begin);\n\n'
         'void __wrap___register_frame_info(const void* begin, void* object)\n{\n'
         '    BUSTER_UNUSED(begin);\n    BUSTER_UNUSED(object);\n}\n\n'
         'void* __wrap___deregister_frame_info(const void* begin)\n{\n'
         '    BUSTER_UNUSED(begin);\n    return NULL;\n}',
         '// wrap symbols provided by plain cc_plain.o'),
    ]
    if fresh_map:
        cc_hunks.append((
            'allow_fresh true on large single',
            '                            (void)wf_elf_map_begin_cold(&eng, dst_o, init_res, is_unity, true, fallback_huge);\n',
            '                            (void)wf_elf_map_begin_cold(&eng, dst_o, init_res, true, true, fallback_huge);\n'
        ))
    patch_file(os.path.join(adir, 'cc.c'), cc_hunks)

    # 4. engine.h: include m0_e2e_dbg.h, add tile->pos pointers (NO pos_buf0 inside WfTile!), add WfEngine dbg fields
    patch_file(os.path.join(cdir, 'engine.h'), [
        ('include m0_e2e_dbg.h',
         '#include <stdint.h>\n',
         '#include <stdint.h>\n#include "m0_e2e_dbg.h"\n'),
        ('WfTile pos ptrs',
         '    uint32_t* buf1_data;\n',
         '    uint32_t* buf1_data;\n    uint32_t* pos;\n    uint32_t* alt_pos;\n    uint32_t* buf1_pos;\n'),
        ('WfEngine hot tok_pos + cur_pos',
         '    const uint32_t* tok_data;\n',
         '    const uint32_t* tok_data;\n    const uint32_t* tok_pos;\n    uint32_t cur_pos;\n'),
        ('WfEngine dbg fields at tail',
         '#if BUSTER_WF_CXX\n    CxxUnit cxx;\n#endif\n};',
         '    int8_t* lazy_tok_dpos;\n'
         '    uint32_t* lazy_tok_esc;\n'
         '    uint16_t* lazy_esc_off;\n'
         '    uint32_t lazy_tok_esc_n;\n'
         '    uint32_t* pp_defer_pos;\n'
         '    M0NlState* m0_nl;\n'
         '    M0DbgWork* m0_wk;\n'
         '    M0DbgOut* m0_out;\n'
         '#if M0_MOP_MODE == 2\n'
         '    uint32_t pos_log_n;\n'
         '    uint32_t pos_log_last_mc;\n'
         '    uint32_t pos_log_last_pos;\n'
         '    uint32_t pos_log_mc[BUSTER_WF_MOP_RING_CAP + 64u];\n'
         '    uint32_t pos_log_val[BUSTER_WF_MOP_RING_CAP + 64u];\n'
         '#endif\n'
         '    uint32_t mop_pos[BUSTER_WF_MOP_RING_CAP + 64u] __attribute__((aligned(64)));\n'
         '    uint32_t expr_vstk_pos[BUSTER_WF_EXPR_STACK_CAP];\n'
         '    uint32_t expr_ostk_pos[BUSTER_WF_EXPR_STACK_CAP];\n'
         '#if BUSTER_WF_CXX\n    CxxUnit cxx;\n#endif\n};'),
    ])

    # 5. unit.c: init m0_dbg_init_cold, reset per unit, wire tile->pos + tile-chunked nl scan + multi-span writev
    patch_file(os.path.join(cdir, 'unit.c'), [
        ('grow lazy_tok_dpos',
         '        uint32_t* const nd = (uint32_t*)wf_grow_alloc_cold(eng, (uint64_t)(ncap + 64u) * sizeof(uint32_t));\n'
         '        if (nk != NULL && nd != NULL)\n'
         '        {\n'
         '            const uint32_t live = eng->lazy_tok_used;\n'
         '            if (live > 0u)\n'
         '            {\n'
         '                memcpy(nk, eng->lazy_tok_k, live);\n'
         '                memcpy(nd, eng->lazy_tok_d, (size_t)live * sizeof(uint32_t));\n'
         '            }\n'
         '            eng->lazy_tok_k = nk;\n'
         '            eng->lazy_tok_d = nd;',
         '        uint32_t* const nd = (uint32_t*)wf_grow_alloc_cold(eng, (uint64_t)(ncap + 64u) * sizeof(uint32_t));\n'
         '        int8_t* const np = (int8_t*)wf_grow_alloc_cold(eng, (uint64_t)(ncap + 64u));\n'
         '        if (nk != NULL && nd != NULL && np != NULL)\n'
         '        {\n'
         '            const uint32_t live = eng->lazy_tok_used;\n'
         '            if (live > 0u)\n'
         '            {\n'
         '                memcpy(nk, eng->lazy_tok_k, live);\n'
         '                memcpy(nd, eng->lazy_tok_d, (size_t)live * sizeof(uint32_t));\n'
         '                memcpy(np, eng->lazy_tok_dpos, (size_t)live);\n'
         '            }\n'
         '            eng->lazy_tok_k = nk;\n'
         '            eng->lazy_tok_d = nd;\n'
         '            eng->lazy_tok_dpos = np;'),
        ('call m0_dbg_init_cold at end of wf_engine_init_ex',
         '        hs->persistent_end = hs->used;\n'
         '        eng->vfs_floor = (uint32_t)vfs_slab.used;\n',
         '        hs->persistent_end = hs->used;\n'
         '        eng->vfs_floor = (uint32_t)vfs_slab.used;\n'
         '        ok = ok && m0_dbg_init_cold(eng, init_flags);\n'),
        ('reset dbg state in prepare_unit',
         'static void wf_prepare_unit_cold(WfEngine* eng)\n{\n',
         'static void wf_prepare_unit_cold(WfEngine* eng)\n{\n    m0_dbg_reset_unit(eng);\n'),
        ('copy pos + tile-chunked nl scan after wf_lex_tile',
         '            uint8_t* const out_k = ltile->kind;\n'
         '            uint32_t* const out_d = ltile->data;\n'
         '            uint32_t raw_end = 0u;\n'
         '            uint32_t n = fill;\n'
         '            const uint32_t ps_lex = wf_perf_push(eng, WF_STG_LEX);\n'
         '            const uint64_t t0 = timed ? wf_now_ns() : 0u;\n'
         '            if (use_raw)\n'
         '            {\n'
         '                const uint32_t room = lex_cap - fill;\n'
         '                const uint32_t raw_cap = room < BUSTER_WF_PP_SUBTILE_CAP ? room : BUSTER_WF_PP_SUBTILE_CAP;\n'
         '                ltile->kind = ltile->alt_kind;\n'
         '                ltile->data = ltile->alt_data;\n'
         '                raw_end = wf_lex_tile(eng, 0u, raw_cap);\n'
         '            }\n'
         '            else\n'
         '            {\n'
         '                const uint32_t sub_cap = (BUSTER_WF_PP_SUBTILE_CAP != 0u && !eng->hdr_rec_active && eng->has_macros &&\n'
         '                                          fill + BUSTER_WF_PP_SUBTILE_CAP < lex_cap)\n'
         '                                             ? (fill + BUSTER_WF_PP_SUBTILE_CAP) : lex_cap;\n'
         '                n = wf_lex_tile(eng, fill, sub_cap);\n'
         '            }',
         '            uint8_t* const out_k = ltile->kind;\n'
         '            uint32_t* const out_d = ltile->data;\n'
         '            uint32_t* const out_p = ltile->pos;\n'
         '            uint32_t raw_end = 0u;\n'
         '            uint32_t n = fill;\n'
         '            const uint32_t m0_lex_lo = (uint32_t)eng->lex_pos;\n'
         '            const uint32_t ps_lex = wf_perf_push(eng, WF_STG_LEX);\n'
         '            const uint64_t t0 = timed ? wf_now_ns() : 0u;\n'
         '            if (use_raw)\n'
         '            {\n'
         '                const uint32_t room = lex_cap - fill;\n'
         '                const uint32_t raw_cap = room < BUSTER_WF_PP_SUBTILE_CAP ? room : BUSTER_WF_PP_SUBTILE_CAP;\n'
         '                ltile->kind = ltile->alt_kind;\n'
         '                ltile->data = ltile->alt_data;\n'
         '                ltile->pos = ltile->alt_pos;\n'
         '                raw_end = wf_lex_tile(eng, 0u, raw_cap);\n'
         '                if (raw_end > 0u) { m0_copy_lex_pos(ltile->pos, ltile->data, raw_end, m0_lex_lo, (uint32_t)eng->lex_pos); }\n'
         '            }\n'
         '            else\n'
         '            {\n'
         '                const uint32_t sub_cap = (BUSTER_WF_PP_SUBTILE_CAP != 0u && !eng->hdr_rec_active && eng->has_macros &&\n'
         '                                          fill + BUSTER_WF_PP_SUBTILE_CAP < lex_cap)\n'
         '                                             ? (fill + BUSTER_WF_PP_SUBTILE_CAP) : lex_cap;\n'
         '                n = wf_lex_tile(eng, fill, sub_cap);\n'
         '                if (n > fill) { m0_copy_lex_pos(ltile->pos + fill, ltile->data + fill, n - fill, m0_lex_lo, (uint32_t)eng->lex_pos); }\n'
         '            }\n'
         '            if (eng->m0_nl != NULL && eng->inc_depth == 0u) { m0_nl_scan_to(eng->m0_nl, eng->src_arena, (uint32_t)eng->lex_pos); }'),
        ('restore out_p on hdr_replay',
         '                if (use_raw)\n'
         '                {\n'
         '                    ltile->kind = out_k;\n'
         '                    ltile->data = out_d;\n'
         '                    ltile->count = fill;\n'
         '                }\n'
         '                const WfHdrVariant* const rv = eng->hdr_replay_var;',
         '                if (use_raw)\n'
         '                {\n'
         '                    ltile->kind = out_k;\n'
         '                    ltile->data = out_d;\n'
         '                    ltile->pos = out_p;\n'
         '                    ltile->count = fill;\n'
         '                }\n'
         '                const WfHdrVariant* const rv = eng->hdr_replay_var;'),
        ('restore out_p after raw intern',
         '                if (use_raw)\n'
         '                {\n'
         '                    wf_intern_tile(eng, 0u);\n'
         '                    raw_end = ltile->count;\n'
         '                    ltile->kind = out_k;\n'
         '                    ltile->data = out_d;\n'
         '                }',
         '                if (use_raw)\n'
         '                {\n'
         '                    wf_intern_tile(eng, 0u);\n'
         '                    raw_end = ltile->count;\n'
         '                    ltile->kind = out_k;\n'
         '                    ltile->data = out_d;\n'
         '                    ltile->pos = out_p;\n'
         '                }'),
        ('restore out_p on empty raw',
         '                if (use_raw)\n'
         '                {\n'
         '                    ltile->kind = out_k;\n'
         '                    ltile->data = out_d;\n'
         '                    ltile->count = fill;\n'
         '                }\n'
         '                if (eng->lex_stopped_at_dir)',
         '                if (use_raw)\n'
         '                {\n'
         '                    ltile->kind = out_k;\n'
         '                    ltile->data = out_d;\n'
         '                    ltile->pos = out_p;\n'
         '                    ltile->count = fill;\n'
         '                }\n'
         '                if (eng->lex_stopped_at_dir)'),
        ('save defer pos',
         '                eng->pp_work_out[di].kind = tile->kind[lower_end + di];\n'
         '                eng->pp_work_out[di].data = tile->data[lower_end + di];\n',
         '                eng->pp_work_out[di].kind = tile->kind[lower_end + di];\n'
         '                eng->pp_work_out[di].data = tile->data[lower_end + di];\n'
         '                eng->pp_defer_pos[di] = tile->pos[lower_end + di];\n'),
        ('restore defer pos on grow',
         '                        tile->kind[lower_end + di] = eng->pp_work_out[di].kind;\n'
         '                        tile->data[lower_end + di] = eng->pp_work_out[di].data;\n',
         '                        tile->kind[lower_end + di] = eng->pp_work_out[di].kind;\n'
         '                        tile->data[lower_end + di] = eng->pp_work_out[di].data;\n'
         '                        tile->pos[lower_end + di] = eng->pp_defer_pos[di];\n'),
        ('carry forward tile pos',
         '                memmove(tile->kind, tile->kind + consumed, rem_lower);\n'
         '                memmove(tile->data, tile->data + consumed, (size_t)rem_lower * sizeof(uint32_t));\n',
         '                memmove(tile->kind, tile->kind + consumed, rem_lower);\n'
         '                memmove(tile->data, tile->data + consumed, (size_t)rem_lower * sizeof(uint32_t));\n'
         '                memmove(tile->pos, tile->pos + consumed, (size_t)rem_lower * sizeof(uint32_t));\n'),
        ('restore defer pos after carry',
         '                tile->kind[rem_lower + di] = eng->pp_work_out[di].kind;\n'
         '                tile->data[rem_lower + di] = eng->pp_work_out[di].data;\n',
         '                tile->kind[rem_lower + di] = eng->pp_work_out[di].kind;\n'
         '                tile->data[rem_lower + di] = eng->pp_work_out[di].data;\n'
         '                tile->pos[rem_lower + di] = eng->pp_defer_pos[di];\n'),
        ('direct writev multi-span debug sections',
         '                struct iovec vec[7];',
         '                struct iovec vec[16];'),
        ('append dbg iovecs in direct writev',
         '                if (cursor < eng->elf_out_size)\n'
         '                {\n'
         '                    vec[nvec].iov_base = eng->elf_out + cursor;\n'
         '                    vec[nvec].iov_len = eng->elf_out_size - cursor;\n'
         '                    nvec += 1u;\n'
         '                }',
         '                if (cursor < eng->elf_out_size)\n'
         '                {\n'
         '                    vec[nvec].iov_base = eng->elf_out + cursor;\n'
         '                    vec[nvec].iov_len = eng->elf_out_size - cursor;\n'
         '                    nvec += 1u;\n'
         '                }\n'
         '                if (eng->m0_out != NULL)\n'
         '                {\n'
         '                    const M0DbgOut* const mo = eng->m0_out;\n'
         '                    const uint32_t lo_b = (eng->m0_wk != NULL ? eng->m0_wk->lists_n : 0u) * 4u;\n'
         '                    const uint32_t ro_b = (eng->m0_wk != NULL ? eng->m0_wk->rngs_n : 0u) * 4u;\n'
         '                    const struct iovec ds[9] = {\n'
         '                        { mo->sec_line, mo->sec_line_used }, { mo->sec_types, mo->sec_types_used },\n'
         '                        { mo->sec_info, mo->sec_info_used }, { mo->sec_loc, mo->sec_loc_used },\n'
         '                        { mo->loc_offsets, lo_b }, { mo->sec_rng, mo->sec_rng_used },\n'
         '                        { mo->rng_offsets, ro_b }, { mo->sec_misc, mo->sec_misc_used },\n'
         '                        { mo->extra_161k_buf, mo->extra_161k_used },\n'
         '                    };\n'
         '                    for (uint32_t di = 0u; di < 9u; di += 1u) { if (ds[di].iov_len != 0u) vec[nvec++] = ds[di]; }\n'
         '                }'),
        ('writev fallback for small/medium units',
         '            while (ok && sent < eng->elf_out_size)\n',
         '            if (ok && sent == 0u && eng->m0_out != NULL && m0_dbg_total_bytes(eng) != 0u)\n'
         '            {\n'
         '                const M0DbgOut* const mo = eng->m0_out;\n'
         '                const uint32_t lo_b = (eng->m0_wk != NULL ? eng->m0_wk->lists_n : 0u) * 4u;\n'
         '                const uint32_t ro_b = (eng->m0_wk != NULL ? eng->m0_wk->rngs_n : 0u) * 4u;\n'
         '                struct iovec v[10]; uint32_t nv = 0u;\n'
         '                v[nv++] = (struct iovec){ eng->elf_out, eng->elf_out_size };\n'
         '                const struct iovec ds[9] = {\n'
         '                    { mo->sec_line, mo->sec_line_used }, { mo->sec_types, mo->sec_types_used },\n'
         '                    { mo->sec_info, mo->sec_info_used }, { mo->sec_loc, mo->sec_loc_used },\n'
         '                    { mo->loc_offsets, lo_b }, { mo->sec_rng, mo->sec_rng_used },\n'
         '                    { mo->rng_offsets, ro_b }, { mo->sec_misc, mo->sec_misc_used },\n'
         '                    { mo->extra_161k_buf, mo->extra_161k_used },\n'
         '                };\n'
         '                uint32_t want = eng->elf_out_size;\n'
         '                for (uint32_t di = 0u; di < 9u; di += 1u) { if (ds[di].iov_len != 0u) { v[nv++] = ds[di]; want += (uint32_t)ds[di].iov_len; } }\n'
         '                const long w2 = wf_sys_writev_raw(fd, v, (int)nv);\n'
         '                ok = (w2 == (long)want);\n'
         '                sent = eng->elf_out_size;\n'
         '            }\n'
         '            while (ok && sent < eng->elf_out_size)\n'),
    ])

    # 6. intern.c & pp.c (same lossless pos propagation as Hold 3)
    patch_file(os.path.join(cdir, 'intern.c'), [
        ('compact pos init',
         '    uint8_t* const lens = tile->tok_len;\n    uint32_t* const datas = tile->data;\n    const uint32_t count = tile->count;\n    uint32_t w = start_count;\n',
         '    uint8_t* const lens = tile->tok_len;\n    uint32_t* const datas = tile->data;\n    uint32_t* const poss = tile->pos;\n    const uint32_t count = tile->count;\n    uint32_t w = start_count;\n'),
        ('compact pos full64',
         '                _mm512_storeu_si512((void*)(datas + w + 48u), _mm512_loadu_si512((const void*)(datas + r + 48u)));\n',
         '                _mm512_storeu_si512((void*)(datas + w + 48u), _mm512_loadu_si512((const void*)(datas + r + 48u)));\n'
         '                if (poss != NULL)\n'
         '                {\n'
         '                    const __m512i p0 = _mm512_loadu_si512((const void*)(poss + r));\n'
         '                    const __m512i p1 = _mm512_loadu_si512((const void*)(poss + r + 16u));\n'
         '                    const __m512i p2 = _mm512_loadu_si512((const void*)(poss + r + 32u));\n'
         '                    const __m512i p3 = _mm512_loadu_si512((const void*)(poss + r + 48u));\n'
         '                    _mm512_storeu_si512((void*)(poss + w), p0);\n'
         '                    _mm512_storeu_si512((void*)(poss + w + 16u), p1);\n'
         '                    _mm512_storeu_si512((void*)(poss + w + 32u), p2);\n'
         '                    _mm512_storeu_si512((void*)(poss + w + 48u), p3);\n'
         '                }\n'),
        ('compact pos compress',
         '                if (m0 != 0u)\n'
         '                {\n'
         '                    _mm512_storeu_si512((void*)(datas + dw), _mm512_maskz_compress_epi32((__mmask16)m0, _mm512_loadu_si512((const void*)(datas + r))));\n'
         '                    dw += (uint32_t)__builtin_popcount(m0);\n'
         '                }\n'
         '                if (m1 != 0u)\n'
         '                {\n'
         '                    _mm512_storeu_si512((void*)(datas + dw), _mm512_maskz_compress_epi32((__mmask16)m1, _mm512_loadu_si512((const void*)(datas + r + 16u))));\n'
         '                    dw += (uint32_t)__builtin_popcount(m1);\n'
         '                }\n'
         '                if (m2 != 0u)\n'
         '                {\n'
         '                    _mm512_storeu_si512((void*)(datas + dw), _mm512_maskz_compress_epi32((__mmask16)m2, _mm512_loadu_si512((const void*)(datas + r + 32u))));\n'
         '                    dw += (uint32_t)__builtin_popcount(m2);\n'
         '                }\n'
         '                if (m3 != 0u)\n'
         '                {\n'
         '                    _mm512_storeu_si512((void*)(datas + dw), _mm512_maskz_compress_epi32((__mmask16)m3, _mm512_loadu_si512((const void*)(datas + r + 48u))));\n'
         '                    dw += (uint32_t)__builtin_popcount(m3);\n'
         '                }',
         '                if (m0 != 0u)\n'
         '                {\n'
         '                    _mm512_storeu_si512((void*)(datas + dw), _mm512_maskz_compress_epi32((__mmask16)m0, _mm512_loadu_si512((const void*)(datas + r))));\n'
         '                    if (poss != NULL) _mm512_storeu_si512((void*)(poss + dw), _mm512_maskz_compress_epi32((__mmask16)m0, _mm512_loadu_si512((const void*)(poss + r))));\n'
         '                    dw += (uint32_t)__builtin_popcount(m0);\n'
         '                }\n'
         '                if (m1 != 0u)\n'
         '                {\n'
         '                    _mm512_storeu_si512((void*)(datas + dw), _mm512_maskz_compress_epi32((__mmask16)m1, _mm512_loadu_si512((const void*)(datas + r + 16u))));\n'
         '                    if (poss != NULL) _mm512_storeu_si512((void*)(poss + dw), _mm512_maskz_compress_epi32((__mmask16)m1, _mm512_loadu_si512((const void*)(poss + r + 16u))));\n'
         '                    dw += (uint32_t)__builtin_popcount(m1);\n'
         '                }\n'
         '                if (m2 != 0u)\n'
         '                {\n'
         '                    _mm512_storeu_si512((void*)(datas + dw), _mm512_maskz_compress_epi32((__mmask16)m2, _mm512_loadu_si512((const void*)(datas + r + 32u))));\n'
         '                    if (poss != NULL) _mm512_storeu_si512((void*)(poss + dw), _mm512_maskz_compress_epi32((__mmask16)m2, _mm512_loadu_si512((const void*)(poss + r + 32u))));\n'
         '                    dw += (uint32_t)__builtin_popcount(m2);\n'
         '                }\n'
         '                if (m3 != 0u)\n'
         '                {\n'
         '                    _mm512_storeu_si512((void*)(datas + dw), _mm512_maskz_compress_epi32((__mmask16)m3, _mm512_loadu_si512((const void*)(datas + r + 48u))));\n'
         '                    if (poss != NULL) _mm512_storeu_si512((void*)(poss + dw), _mm512_maskz_compress_epi32((__mmask16)m3, _mm512_loadu_si512((const void*)(poss + r + 48u))));\n'
         '                    dw += (uint32_t)__builtin_popcount(m3);\n'
         '                }'),
        ('compact pos scalar 1',
         '                    datas[w] = datas[r];\n                }\n                w += 1u;\n            }\n        }\n    }\n    for (; r < count; r += 1u)',
         '                    datas[w] = datas[r];\n                    if (poss != NULL) poss[w] = poss[r];\n                }\n                w += 1u;\n            }\n        }\n    }\n    for (; r < count; r += 1u)'),
        ('compact pos scalar 2',
         '                datas[w] = datas[r];\n            }\n            w += 1u;\n        }\n    }\n    tile->count = w;',
         '                datas[w] = datas[r];\n                if (poss != NULL) poss[w] = poss[r];\n            }\n            w += 1u;\n        }\n    }\n    tile->count = w;'),
    ])

    patch_file(os.path.join(cdir, 'pp.c'), [
        ('detach tail pos copy',
         '        wf_soa_copy_warm(tile->alt_kind, tile->alt_data, tile->kind + pos, tile->data + pos, rem);\n',
         '        wf_soa_copy_warm(tile->alt_kind, tile->alt_data, tile->kind + pos, tile->data + pos, rem);\n'
         '        if (tile->alt_pos != NULL && tile->pos != NULL) memcpy(tile->alt_pos, tile->pos + pos, (size_t)rem * 4u);\n'),
        ('expand_raw_to_tile pos ptrs',
         '    uint32_t* const out_d = tile->data;\n    bool finished = false;',
         '    uint32_t* const out_d = tile->data;\n    uint32_t* const out_p = tile->pos;\n    const uint32_t* const src_p = tile->alt_pos;\n    bool finished = false;'),
        ('expand_raw literal pos copy',
         '                    _mm512_storeu_si512((void*)(out_d + out_n + 48u), _mm512_loadu_si512((const void*)(src_d + win_base + 48u)));\n',
         '                    _mm512_storeu_si512((void*)(out_d + out_n + 48u), _mm512_loadu_si512((const void*)(src_d + win_base + 48u)));\n'
         '                    if (out_p != NULL && src_p != NULL)\n'
         '                    {\n'
         '                        _mm512_storeu_si512((void*)(out_p + out_n), _mm512_loadu_si512((const void*)(src_p + win_base)));\n'
         '                        _mm512_storeu_si512((void*)(out_p + out_n + 16u), _mm512_loadu_si512((const void*)(src_p + win_base + 16u)));\n'
         '                        _mm512_storeu_si512((void*)(out_p + out_n + 32u), _mm512_loadu_si512((const void*)(src_p + win_base + 32u)));\n'
         '                        _mm512_storeu_si512((void*)(out_p + out_n + 48u), _mm512_loadu_si512((const void*)(src_p + win_base + 48u)));\n'
         '                    }\n'),
        ('expand_raw macro fill inv_pos',
         '                    const uint32_t tag = (uint32_t)(uint8_t)mf64;\n                    bool handled = false;',
         '                    const uint32_t tag = (uint32_t)(uint8_t)mf64;\n'
         '                    const uint32_t m0_out_before = out_n;\n'
         '                    const uint32_t m0_inv_pos = (src_p != NULL) ? src_p[in_i] : 0u;\n'
         '                    bool handled = false;'),
        ('expand_raw macro post fill',
         '                        in_i = next_i;\n                    }\n                }\n            }\n        }\n    }',
         '                        in_i = next_i;\n                    }\n'
         '                    if (out_p != NULL && out_n > m0_out_before && out_n <= BUSTER_WF_TILE_MAX)\n'
         '                    {\n'
         '                        const __m512i vp = _mm512_set1_epi32((int)m0_inv_pos);\n'
         '                        uint32_t mi = m0_out_before;\n'
         '                        _mm512_storeu_si512(out_p + mi, vp);\n'
         '                        if (BUSTER_UNLIKELY(out_n > mi + 16u))\n'
         '                        {\n'
         '                            for (mi += 16u; mi < out_n; mi += 16u) _mm512_storeu_si512(out_p + mi, vp);\n'
         '                        }\n'
         '                    }\n'
         '                }\n            }\n        }\n    }'),
    ])

    # 7. encode.c: include m0_e2e_dbg.c, wire 2A/2B mop_pos, fuse find_rows in wf_encode_flush, flush tile, finalize unit, mapped append!
    patch_file(os.path.join(cdir, 'encode.c'), [
        ('include m0_e2e_dbg.c',
         'static inline __attribute__((always_inline)) void wf_mop_put(WfEngine* eng, uint32_t idx, uint64_t mop)\n'
         '{\n'
         '    eng->mops[idx] = mop;\n'
         '}\n'
         '\n'
         '// Single 8-byte AoS MicroOp store (replaces dual 4-byte disp32 stores -> 3x smaller emitter code, 2x fewer store uops!).\n'
         'static inline __attribute__((always_inline)) void wf_store_mop32(WfEngine* eng, uint32_t mc, uint32_t lo, uint32_t hi)\n'
         '{\n'
         '    eng->mops[mc] = (uint64_t)lo | ((uint64_t)hi << 32);\n'
         '}\n'
         '\n'
         'static inline __attribute__((always_inline)) void wf_emit_mop_fast(WfEngine* eng, uint64_t mop)\n'
         '{\n'
         '    const uint32_t c = eng->mop_count;\n'
         '    eng->mops[c] = mop;\n'
         '    eng->mop_count = c + 1u;\n'
         '}\n'
         '\n'
         'static inline __attribute__((always_inline)) void wf_maybe_flush_mops(WfEngine* eng)\n'
         '{\n'
         '    if (BUSTER_UNLIKELY(eng->mop_count >= BUSTER_WF_MOP_MID_FLUSH_AT))\n'
         '    {\n'
         '        wf_encode_flush(eng);\n'
         '    }\n'
         '}\n'
         '\n'
         'static inline void wf_emit_mop(WfEngine* eng, uint64_t mop)\n'
         '{\n'
         '    const uint32_t c = eng->mop_count;\n'
         '    eng->mops[c] = mop;\n'
         '    eng->mop_count = c + 1u;',
         '#include "m0_e2e_dbg.c"\n'
         'static inline __attribute__((always_inline)) void m0_dbg_set_pos(WfEngine* eng, uint32_t mc, uint32_t pos)\n'
         '{\n'
         '    eng->cur_pos = pos;\n'
         '#if M0_MOP_MODE == 2\n'
         '    if (__builtin_expect(pos != eng->pos_log_last_pos || mc == eng->pos_log_last_mc, 1))\n'
         '    {\n'
         '        const uint32_t n = eng->pos_log_n;\n'
         '        const uint32_t idx = n - (uint32_t)(n != 0u && eng->pos_log_last_mc == mc);\n'
         '        eng->pos_log_mc[idx] = mc;\n'
         '        eng->pos_log_val[idx] = pos;\n'
         '        eng->pos_log_last_mc = mc;\n'
         '        eng->pos_log_last_pos = pos;\n'
         '        eng->pos_log_n = idx + 1u;\n'
         '    }\n'
         '#else\n'
         '    (void)mc;\n'
         '#endif\n'
         '}\n'
         'static inline __attribute__((always_inline)) void wf_mop_put(WfEngine* eng, uint32_t idx, uint64_t mop)\n'
         '{\n'
         '    eng->mops[idx] = mop;\n'
         '#if M0_MOP_MODE == 1\n'
         '    eng->mop_pos[idx] = eng->cur_pos;\n'
         '#endif\n'
         '}\n'
         'static inline __attribute__((always_inline)) void wf_store_mop32(WfEngine* eng, uint32_t mc, uint32_t lo, uint32_t hi)\n'
         '{\n'
         '    eng->mops[mc] = (uint64_t)lo | ((uint64_t)hi << 32);\n'
         '#if M0_MOP_MODE == 1\n'
         '    eng->mop_pos[mc] = eng->cur_pos;\n'
         '#endif\n'
         '}\n'
         'static inline __attribute__((always_inline)) void wf_emit_mop_fast(WfEngine* eng, uint64_t mop)\n'
         '{\n'
         '    const uint32_t c = eng->mop_count;\n'
         '    eng->mops[c] = mop;\n'
         '#if M0_MOP_MODE == 1\n'
         '    eng->mop_pos[c] = eng->cur_pos;\n'
         '#endif\n'
         '    eng->mop_count = c + 1u;\n'
         '}\n'
         'static inline __attribute__((always_inline)) void wf_maybe_flush_mops(WfEngine* eng)\n'
         '{\n'
         '    if (BUSTER_UNLIKELY(eng->mop_count >= BUSTER_WF_MOP_MID_FLUSH_AT))\n'
         '    {\n'
         '        wf_encode_flush(eng);\n'
         '    }\n'
         '}\n'
         'static inline void wf_emit_mop(WfEngine* eng, uint64_t mop)\n'
         '{\n'
         '    const uint32_t c = eng->mop_count;\n'
         '    eng->mops[c] = mop;\n'
         '#if M0_MOP_MODE == 1\n'
         '    eng->mop_pos[c] = eng->cur_pos;\n'
         '#endif\n'
         '    eng->mop_count = c + 1u;'),
        ('2B expand at flush start',
         '        if (!done)\n        {\n            for (uint32_t b = 0u; b < padded; b += 16u)',
         '        if (!done)\n        {\n'
         '#if M0_MOP_MODE == 2\n'
         '            const uint32_t pln = eng->pos_log_n;\n'
         '            if (pln != 0u)\n'
         '            {\n'
         '                eng->pos_log_mc[pln] = padded;\n'
         '                uint32_t* const mp = eng->mop_pos;\n'
         '                const uint32_t* const lmc = eng->pos_log_mc;\n'
         '                const uint32_t* const lval = eng->pos_log_val;\n'
         '                for (uint32_t k = 0u; k < pln; k += 1u)\n'
         '                {\n'
         '                    const uint32_t a = lmc[k], e = lmc[k + 1u];\n'
         '                    const __m256i vp = _mm256_set1_epi32((int)lval[k]);\n'
         '                    _mm256_storeu_si256((__m256i*)(mp + a), vp);\n'
         '                    if (BUSTER_UNLIKELY(e > a + 8u))\n'
         '                    {\n'
         '                        for (uint32_t q = a + 8u; q < e; q += 8u) _mm256_storeu_si256((__m256i*)(mp + q), vp);\n'
         '                    }\n'
         '                }\n'
         '                eng->pos_log_n = 0u;\n'
         '                eng->pos_log_last_mc = UINT32_MAX;\n'
         '            }\n'
         '#endif\n'
         '            M0DbgWork* const m0wk = eng->m0_wk;\n'
         '            const bool m0_on = (m0wk != NULL && m0wk->row_n + padded < M0_TILE_ROW_CAP && m0wk->jmp_n + padded < M0_TILE_JMP_CAP);\n'
         '            uint32_t m0_rn = m0_on ? m0wk->row_n : 0u;\n'
         '            uint32_t m0_jn = m0_on ? m0wk->jmp_n : 0u;\n'
         '            uint32_t m0_plbl = m0_on ? m0wk->pending_lbl : 0u;\n'
         '            uint32_t m0_prev_pos = m0_on ? m0wk->prev_mop_pos : UINT32_MAX;\n'
         '            uint32_t* const m0_lbl_rg = m0_on ? m0wk->lbl_row_gen : NULL;\n'
         '            const uint32_t m0_gen_hi = m0_on ? ((m0wk->lbl_base & 0xffffu) << 16) : 0u;\n'
         '            const __m512i m0_v_below = _mm512_setr_epi32(0x0000,0x0001,0x0003,0x0007,0x000f,0x001f,0x003f,0x007f,0x00ff,0x01ff,0x03ff,0x07ff,0x0fff,0x1fff,0x3fff,0x7fff);\n'
         '            for (uint32_t b = 0u; b < padded; b += 16u)'),
        ('fused find_rows inside wf_encode_flush',
         '                text_pos += n0 + n1;\n            }\n\n            eng->patch_count = pc;',
         '                if (BUSTER_LIKELY(m0_on))\n'
         '                {\n'
         '                    const __m512i v_pos = _mm512_loadu_si512(eng->mop_pos + b);\n'
         '                    const __mmask16 km_real = _mm_test_epi8_mask(len_b16, len_b16);\n'
         '                    const uint32_t empty = 0xffffu ^ (uint32_t)km_real;\n'
         '                    const uint32_t after = empty + (uint32_t)km_lbl + m0_plbl;\n'
         '                    const uint32_t at_lbl = after & (uint32_t)km_real;\n'
         '                    const __m512i v_prev = _mm512_set1_epi32((int)m0_prev_pos);\n'
         '                    const __mmask16 km_starts = (__mmask16)(_mm512_mask_cmpneq_epi32_mask(km_real, v_pos, _mm512_alignr_epi32(v_pos, v_prev, 15)) | at_lbl);\n'
         '                    _mm512_storeu_si512(m0wk->row_off_buf + 1u + m0_rn, _mm512_maskz_compress_epi32(km_starts, v_off));\n'
         '                    _mm512_storeu_si512(m0wk->row_pos_buf + 1u + m0_rn, _mm512_maskz_compress_epi32(km_starts, v_pos));\n'
         '                    const __m512i v_ridx = _mm512_add_epi32(_mm512_set1_epi32((int)(m0_gen_hi | m0_rn)),\n'
         '                                                            _mm512_popcnt_epi32(_mm512_and_si512(_mm512_set1_epi32((int)(uint32_t)km_starts), m0_v_below)));\n'
         '                    const __m128i ridx_x = _mm512_castsi512_si128(_mm512_maskz_compress_epi32(km_lbl, v_ridx));\n'
         '                    const uint64_t ridx01 = (uint64_t)_mm_cvtsi128_si64(ridx_x);\n'
         '                    const uint64_t ridx23 = (uint64_t)_mm_extract_epi64(ridx_x, 1);\n'
         '                    m0_lbl_rg[(uint32_t)lid01] = (uint32_t)ridx01;\n'
         '                    m0_lbl_rg[(uint32_t)(lid01 >> 32)] = (uint32_t)(ridx01 >> 32);\n'
         '                    m0_lbl_rg[(uint32_t)lid23] = (uint32_t)ridx23;\n'
         '                    m0_lbl_rg[(uint32_t)(lid23 >> 32)] = (uint32_t)(ridx23 >> 32);\n'
         '                    _mm512_storeu_si512(m0wk->jmp_pos + m0_jn, _mm512_maskz_compress_epi32(km_br, v_pos));\n'
         '                    _mm512_storeu_si512(m0wk->jmp_lbl + m0_jn, _mm512_maskz_compress_epi32(km_br, v_imm_raw));\n'
         '                    m0_rn += (uint32_t)__builtin_popcount((uint32_t)km_starts);\n'
         '                    m0_jn += n_br;\n'
         '                    m0_plbl = after >> 16;\n'
         '                    m0_prev_pos = eng->mop_pos[b + 15u];\n'
         '                }\n'
         '                text_pos += n0 + n1;\n            }\n\n'
         '            if (m0_on)\n'
         '            {\n'
         '                m0wk->row_n = m0_rn;\n'
         '                m0wk->jmp_n = m0_jn;\n'
         '                m0wk->pending_lbl = m0_plbl;\n'
         '                m0wk->prev_mop_pos = m0_prev_pos;\n'
         '            }\n'
         '            eng->patch_count = pc;'),
        ('call m0_dbg_flush_tile at tile patch end',
         '    eng->patch_count = 0u;\n'
         '    eng->label_count = 0u;\n'
         '    eng->fn_fixup_count = 0u;\n',
         '    m0_dbg_flush_tile(eng);\n'
         '    eng->patch_count = 0u;\n'
         '    eng->label_count = 0u;\n'
         '    eng->fn_fixup_count = 0u;\n'),
        ('finalize unit debug sections in wf_build_elf',
         '        if (BUSTER_UNLIKELY(eng->tls_reloc_count != 0u))\n',
         '        m0_dbg_finalize_unit(eng);\n'
         '        if (BUSTER_UNLIKELY(eng->tls_reloc_count != 0u))\n'),
        ('non-const total_size',
         '                const uint32_t total_size = shdr_off + sh_count * (uint32_t)sizeof(Elf64_Shdr);\n',
         '                uint32_t total_size = shdr_off + sh_count * (uint32_t)sizeof(Elf64_Shdr);\n'),
        ('mapped elf append real dbg sections',
         '                    eng->elf_out_size = total_size;\n',
         '                    if (eng->elf_map != NULL && eng->m0_out != NULL)\n'
         '                    {\n'
         '                        const uint32_t dbg_b = m0_dbg_total_bytes(eng);\n'
         '                        if (dbg_b != 0u && wf_elf_map_ensure_cold(eng, total_size + dbg_b, BUSTER_WF_MMAP_POP_CHUNK))\n'
         '                        {\n'
         '                            const M0DbgOut* const mo = eng->m0_out;\n'
         '                            const uint32_t lo_b = (eng->m0_wk != NULL ? eng->m0_wk->lists_n : 0u) * 4u;\n'
         '                            const uint32_t ro_b = (eng->m0_wk != NULL ? eng->m0_wk->rngs_n : 0u) * 4u;\n'
         '                            uint8_t* dst = eng->elf_out + total_size;\n'
         '                            if (mo->sec_line_used)  { memcpy(dst, mo->sec_line, mo->sec_line_used); dst += mo->sec_line_used; }\n'
         '                            if (mo->sec_types_used) { memcpy(dst, mo->sec_types, mo->sec_types_used); dst += mo->sec_types_used; }\n'
         '                            if (mo->sec_info_used)  { memcpy(dst, mo->sec_info, mo->sec_info_used); dst += mo->sec_info_used; }\n'
         '                            if (mo->sec_loc_used)   { memcpy(dst, mo->sec_loc, mo->sec_loc_used); dst += mo->sec_loc_used; }\n'
         '                            if (lo_b)               { memcpy(dst, mo->loc_offsets, lo_b); dst += lo_b; }\n'
         '                            if (mo->sec_rng_used)   { memcpy(dst, mo->sec_rng, mo->sec_rng_used); dst += mo->sec_rng_used; }\n'
         '                            if (ro_b)               { memcpy(dst, mo->rng_offsets, ro_b); dst += ro_b; }\n'
         '                            if (mo->sec_misc_used)  { memcpy(dst, mo->sec_misc, mo->sec_misc_used); dst += mo->sec_misc_used; }\n'
         '                            if (mo->extra_161k_used){ memcpy(dst, mo->extra_161k_buf, mo->extra_161k_used); dst += mo->extra_161k_used; }\n'
         '                            total_size += dbg_b;\n'
         '                        }\n'
         '                    }\n'
         '                    eng->elf_out_size = total_size;\n'),
    ])

    # 8. lower.c: deferred pos encode/decode + wf_em_raw + rec_vars + set_pos!
    patch_file(os.path.join(cdir, 'lower.c'), [
        ('lazy_tok_d read 1',
         '            memcpy(dd, eng->lazy_tok_d + tok_off, (size_t)tok_len * sizeof(uint32_t));\n',
         '            memcpy(dd, eng->lazy_tok_d + tok_off, (size_t)tok_len * sizeof(uint32_t));\n'
         '            if (eng->lazy_tile->pos != NULL && eng->lazy_tok_dpos != NULL) m0_lazy_decode_pos(eng->lazy_tile->pos, eng->lazy_tok_dpos, eng->lazy_tok_esc, eng->lazy_esc_off, tok_off, tok_len);\n'),
        ('lazy_tok_d write struct body',
         '                            memcpy(eng->lazy_tok_d + off, datas + p + 1u, (size_t)blen * sizeof(uint32_t));\n',
         '                            memcpy(eng->lazy_tok_d + off, datas + p + 1u, (size_t)blen * sizeof(uint32_t));\n'
         '                            if (eng->lazy_tok_dpos != NULL && tile->pos != NULL) m0_lazy_encode_pos(eng->lazy_tok_dpos, eng->lazy_tok_esc, eng->lazy_esc_off, &eng->lazy_tok_esc_n, off, tile->pos + p + 1u, blen);\n'),
        ('lazy_tok_d write proto/qfn',
         'memcpy(eng->lazy_tok_d + off, datas + ps, (size_t)plen * sizeof(uint32_t));\n',
         'memcpy(eng->lazy_tok_d + off, datas + ps, (size_t)plen * sizeof(uint32_t));\n'
         'if (eng->lazy_tok_dpos != NULL && tile->pos != NULL) m0_lazy_encode_pos(eng->lazy_tok_dpos, eng->lazy_tok_esc, eng->lazy_esc_off, &eng->lazy_tok_esc_n, off, tile->pos + ps, plen);\n', 3),
        ('lazy_tok_d write deferred fn',
         '        memcpy(eng->lazy_tok_d + off + lead, eng->tile->data + first, (size_t)len * sizeof(uint32_t));\n',
         '        memcpy(eng->lazy_tok_d + off + lead, eng->tile->data + first, (size_t)len * sizeof(uint32_t));\n'
         '        if (eng->lazy_tok_dpos != NULL && eng->tile->pos != NULL)\n'
         '        {\n'
         '            if (lead != 0u)\n'
         '            {\n'
         '                if (eng->lazy_esc_off != NULL) eng->lazy_esc_off[m0_lazy_esc_slot(off)] = (uint16_t)(eng->lazy_tok_esc_n & M0_LAZY_ESC_MASK);\n'
         '                eng->lazy_tok_dpos[off] = (int8_t)-128;\n'
         '                eng->lazy_tok_esc[eng->lazy_tok_esc_n++ & M0_LAZY_ESC_MASK] = (len != 0u) ? eng->tile->pos[first] : 0u;\n'
         '            }\n'
         '            m0_lazy_encode_pos(eng->lazy_tok_dpos, eng->lazy_tok_esc, eng->lazy_esc_off, &eng->lazy_tok_esc_n, off + lead, eng->tile->pos + first, len);\n'
         '        }\n'),
        ('lazy_tok_d write fast qfn simd',
         '                                                            _mm512_storeu_si512((void*)(eng->lazy_tok_d + off), _mm512_loadu_si512((const void*)(datas + ps)));\n',
         '                                                            _mm512_storeu_si512((void*)(eng->lazy_tok_d + off), _mm512_loadu_si512((const void*)(datas + ps)));\n'
         '                                                            if (eng->lazy_tok_dpos != NULL && tile->pos != NULL) m0_lazy_encode_pos(eng->lazy_tok_dpos, eng->lazy_tok_esc, eng->lazy_esc_off, &eng->lazy_tok_esc_n, off, tile->pos + ps, plen);\n'),
        ('lazy_tok_d read own_data',
         '                    memcpy(own_data + 1u, eng->lazy_tok_d + d->param_off, (size_t)plen * sizeof(uint32_t));\n',
         '                    memcpy(own_data + 1u, eng->lazy_tok_d + d->param_off, (size_t)plen * sizeof(uint32_t));\n'
         '                    if (eng->lazy_tile->pos != NULL && eng->lazy_tok_dpos != NULL) { m0_lazy_decode_pos(eng->lazy_tile->pos + 1u, eng->lazy_tok_dpos, eng->lazy_tok_esc, eng->lazy_esc_off, d->param_off, plen); eng->lazy_tile->pos[0] = (plen != 0u) ? eng->lazy_tile->pos[1] : eng->cur_pos; }\n'),
        ('wf_em_raw mop_pos',
         'static inline __attribute__((always_inline)) void wf_em_raw(WfEngine* eng, uint32_t lo, uint32_t hi)\n'
         '{\n'
         '    const uint32_t c = eng->mop_count;\n'
         '    eng->mops[c] = (uint64_t)lo | ((uint64_t)hi << 32);\n'
         '    eng->mop_count = c + 1u;\n'
         '}',
         'static inline __attribute__((always_inline)) void wf_em_raw(WfEngine* eng, uint32_t lo, uint32_t hi)\n'
         '{\n'
         '    const uint32_t c = eng->mop_count;\n'
         '    eng->mops[c] = (uint64_t)lo | ((uint64_t)hi << 32);\n'
         '#if M0_MOP_MODE == 1\n'
         '    eng->mop_pos[c] = eng->cur_pos;\n'
         '#endif\n'
         '    eng->mop_count = c + 1u;\n'
         '}'),
        ('rec locals + scopes',
         '    eng->binds[ident_id] = nb;\n}\n\nstatic inline __attribute__((always_inline)) void wf_bind_pop_to(WfEngine* eng, uint32_t mark)\n{\n    uint32_t uc = eng->undo_count;\n    if (uc > mark)',
         '    eng->binds[ident_id] = nb;\n'
         '    if (wf_bind_is_local_reg(nb) || wf_bind_is_local_stack(nb))\n'
         '    {\n'
         '        m0_rec_local_pm(eng, ident_id, nb, code);\n'
         '    }\n'
         '}\n\nstatic inline __attribute__((always_inline)) void wf_bind_pop_to(WfEngine* eng, uint32_t mark)\n{\n'
         '    uint32_t uc = eng->undo_count;\n'
         '    if (uc > mark && mark > 0u) { m0_rec_scope_pm(eng); }\n'
         '    if (uc > mark)'),
        ('lower_fn tok_pos + rec fn',
         '    eng->tok_kind = tile->kind;\n    eng->tok_data = tile->data;\n',
         '    eng->tok_kind = tile->kind;\n    eng->tok_data = tile->data;\n    eng->tok_pos = tile->pos;\n'
         '    if (tile->pos != NULL && tile->pos[body_start] != 0u) m0_dbg_set_pos(eng, eng->mop_count, tile->pos[body_start]);\n'
         '    m0_rec_fn_pm(eng, fn_id, ret_type);\n'),
        ('rec fast params',
         '                wf_store_mop32(eng, mc++, mop | ((uint32_t)preg << 8) | ((uint32_t)in_r << 12), 0u);\n'
         '                binds[pid] = wf_bind_local_reg(preg, pty);\n'
         '            }\n'
         '            else\n'
         '            {\n'
         '                next_slot -= 8;\n'
         '                wf_store_mop32(eng, mc++, WF_MOP_STORE_DISP | (3u << 6) | ((uint32_t)in_r << 8) | ((uint32_t)WF_REG_RBP << 12), (uint32_t)next_slot);\n'
         '                binds[pid] = wf_bind_local_stack(next_slot, pty);\n'
         '            }',
         '                wf_store_mop32(eng, mc++, mop | ((uint32_t)preg << 8) | ((uint32_t)in_r << 12), 0u);\n'
         '                binds[pid] = wf_bind_local_reg(preg, pty);\n'
         '                m0_rec_param_pm(eng, 0u, pid, pty, (uint32_t)(param_ids[a] >> BUSTER_WF_PARAM_CODE_SHIFT), (uint32_t)(next_callee - 1u) | (a << 8));\n'
         '            }\n'
         '            else\n'
         '            {\n'
         '                next_slot -= 8;\n'
         '                wf_store_mop32(eng, mc++, WF_MOP_STORE_DISP | (3u << 6) | ((uint32_t)in_r << 8) | ((uint32_t)WF_REG_RBP << 12), (uint32_t)next_slot);\n'
         '                binds[pid] = wf_bind_local_stack(next_slot, pty);\n'
         '                m0_rec_param_pm(eng, 1u, pid, pty, (uint32_t)(param_ids[a] >> BUSTER_WF_PARAM_CODE_SHIFT), ((uint32_t)(next_slot - 16) & 0x1fffffu) | (a << 24));\n'
         '            }'),
        ('rec fn close',
         '    eng->mop_count = emc + 3u + ep_callee;\n    if (BUSTER_UNLIKELY(eng->fn_local_align != 0u))',
         '    m0_rec_ev(eng->m0_wk, 6u, 0u, 0u, 0u, 0u, 0u, 0u);\n'
         '    eng->mop_count = emc + 3u + ep_callee;\n    if (BUSTER_UNLIKELY(eng->fn_local_align != 0u))'),
    ])

    # 9. lower_walk_body.c & lower_walk_expr.c (unified m0_dbg_set_pos working for BOTH 2A and 2B!)
    patch_file(os.path.join(cdir, 'lower_walk_body.c'), [
        ('body set_pos',
         '        const uint8_t k = kinds[p];\n',
         '        const uint8_t k = kinds[p];\n#if !BUSTER_WF_WALK_IR\n        if (tile->pos != NULL) m0_dbg_set_pos(eng, eng->mop_count, tile->pos[p]);\n#endif\n'),
    ])
    patch_file(os.path.join(cdir, 'lower_walk_expr.c'), [
        ('expr pos decl',
         '        uint32_t mc = eng->mop_count;\n        WfVal vtop = wf_val_pack(0u, BUSTER_WF_VAL_IMM, wf_ty_scalar(2u, false), 0);\n',
         '        uint32_t mc = eng->mop_count;\n        WfVal vtop = wf_val_pack(0u, BUSTER_WF_VAL_IMM, wf_ty_scalar(2u, false), 0);\n'
         '        uint32_t vtop_pos = eng->cur_pos, otop_pos = eng->cur_pos;\n'),
        ('ident pos',
         '                    const uint32_t id = eng->tok_data[p];\n                    const uint8_t k1 = kinds[p + 1u];\n',
         '                    const uint32_t id = eng->tok_data[p];\n                    const uint8_t k1 = kinds[p + 1u];\n'
         '                    vtop_pos = eng->tok_pos[p]; m0_dbg_set_pos(eng, mc, vtop_pos);\n'),
        ('int pos',
         '                    vtop = wf_val_pack(0u, BUSTER_WF_VAL_IMM, 2u, (int32_t)eng->tok_data[p++]);\n',
         '                    vtop_pos = eng->tok_pos[p];\n'
         '                    vtop = wf_val_pack(0u, BUSTER_WF_VAL_IMM, 2u, (int32_t)eng->tok_data[p++]);\n'),
        ('unary push otop_pos',
         '                            eng->expr_ostk[sb + (d_osp & 0x3fu)] = otop;\n                            d_osp += 1u;\n                        }\n                    }\n                    otop = (d_osp & 0xff000000u) | 0xe0100u | (uint32_t)k;',
         '                            eng->expr_ostk[sb + (d_osp & 0x3fu)] = otop;\n#if !BUSTER_WF_WALK_IR\n                            eng->expr_ostk_pos[sb + (d_osp & 0x3fu)] = otop_pos;\n#endif\n                            d_osp += 1u;\n                        }\n                    }\n#if !BUSTER_WF_WALK_IR\n                    otop_pos = eng->tok_pos[p];\n#endif\n                    otop = (d_osp & 0xff000000u) | 0xe0100u | (uint32_t)k;'),
        ('postfix arrow pos',
         '                            const uint32_t need_ld = (uint32_t)(is_arrow && (vtop & BUSTER_WF_VAL_LVAL) != 0u);\n                            wf_mop_put(eng, mc, wf_mop_pack(WF_MOP_LOAD_DISP, 3u, sv, base_reg, 0u, 0u, wf_val_disp(vtop)));\n                            mc += need_ld;',
         '                            const uint32_t need_ld = (uint32_t)(is_arrow && (vtop & BUSTER_WF_VAL_LVAL) != 0u);\n                            m0_dbg_set_pos(eng, mc, vtop_pos);\n                            wf_mop_put(eng, mc, wf_mop_pack(WF_MOP_LOAD_DISP, 3u, sv, base_reg, 0u, 0u, wf_val_disp(vtop)));\n                            mc += need_ld;\n                            vtop_pos = eng->tok_pos[p + 1u];'),
        ('pop otop_pos',
         '                    if ((d_osp & 0x3fu) != 0u)\n                    {\n                        d_osp -= 1u;\n                        otop = eng->expr_ostk[sb + (d_osp & 0x3fu)];\n                    }\n                    else\n                    {\n                        otop = 0u;\n                    }',
         '                    const uint32_t op_pos = otop_pos;\n                    if ((d_osp & 0x3fu) != 0u)\n                    {\n                        d_osp -= 1u;\n                        otop = eng->expr_ostk[sb + (d_osp & 0x3fu)];\n                        otop_pos = eng->expr_ostk_pos[sb + (d_osp & 0x3fu)];\n                    }\n                    else\n                    {\n                        otop = 0u;\n                    }'),
        ('assign pos',
         '                                wf_store_mop32(eng, mc, load_lo | ((uint32_t)sreg_v << 8) | ((rv_lo & 15u) << 12), (uint32_t)(rv >> 32));\n                                mc += (uint32_t)((rv_lo & 0x3fu) != (uint32_t)sreg_v);\n                                if (!l_is_reg)',
         '                                m0_dbg_set_pos(eng, mc, vtop_pos);\n                                wf_store_mop32(eng, mc, load_lo | ((uint32_t)sreg_v << 8) | ((rv_lo & 15u) << 12), (uint32_t)(rv >> 32));\n                                mc += (uint32_t)((rv_lo & 0x3fu) != (uint32_t)sreg_v);\n                                m0_dbg_set_pos(eng, mc, op_pos); vtop_pos = op_pos;\n                                if (!l_is_reg)'),
        ('binop pos',
         '                            wf_store_mop32(eng, mc, wf_load_mop_lut[(((lv_lo >> 4) & 3u) << 3) | l_tcls] | ((uint32_t)target_reg << 8) | ((lv_lo & 15u) << 12), (uint32_t)(lv >> 32));\n                            mc += (uint32_t)(!cmp_reg_lv && ((lv_lo & 0x3fu) != (uint32_t)target_reg));\n                            const uint8_t cc = wf_cc_lut[((l_eff | r_eff) >> 2) & 1u][(op_idx - 3u) & 7u];',
         '                            m0_dbg_set_pos(eng, mc, eng->expr_vstk_pos[sb + vsp]);\n                            wf_store_mop32(eng, mc, wf_load_mop_lut[(((lv_lo >> 4) & 3u) << 3) | l_tcls] | ((uint32_t)target_reg << 8) | ((lv_lo & 15u) << 12), (uint32_t)(lv >> 32));\n                            mc += (uint32_t)(!cmp_reg_lv && ((lv_lo & 0x3fu) != (uint32_t)target_reg));\n                            m0_dbg_set_pos(eng, mc, op_pos); vtop_pos = op_pos;\n                            const uint8_t cc = wf_cc_lut[((l_eff | r_eff) >> 2) & 1u][(op_idx - 3u) & 7u];'),
        ('push vstk_pos',
         '                eng->expr_vstk[sb + vsp++] = vtop;\n                if (otop != 0u)\n                {\n                    eng->expr_ostk[sb + (d_osp & 0x3fu)] = otop;\n                    d_osp += 1u;\n                }\n#endif\n                otop = push_op & ~UINT32_C(0x8000);',
         '                eng->expr_vstk_pos[sb + vsp] = vtop_pos;\n                eng->expr_vstk[sb + vsp++] = vtop;\n                if (otop != 0u)\n                {\n                    eng->expr_ostk[sb + (d_osp & 0x3fu)] = otop;\n                    eng->expr_ostk_pos[sb + (d_osp & 0x3fu)] = otop_pos;\n                    d_osp += 1u;\n                }\n                otop_pos = eng->tok_pos[p - 1u];\n#endif\n                otop = push_op & ~UINT32_C(0x8000);'),
    ])


def main():
    mode = sys.argv[1]
    root = sys.argv[2]
    if mode == 'plain':
        patch_plain_dispatch(root)
    elif mode == 'dbg_iovec':
        patch_dbg_copy(root, False)
    elif mode == 'dbg_fresh':
        patch_dbg_copy(root, True)
    else:
        raise RuntimeError(f'unknown mode {mode}')
    print(f'E2E MODE {mode} APPLIED TO {root}')


if __name__ == '__main__':
    main()
