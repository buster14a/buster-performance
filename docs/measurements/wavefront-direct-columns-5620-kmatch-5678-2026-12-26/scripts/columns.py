"""Instrument the original B1 finalizer in a private include tree. No tracked engine edits."""
from pathlib import Path

src = Path("srcroot/src/buster/compiler")
dest = Path("bin/buster/compiler")
dest.mkdir(parents=True, exist_ok=True)
ir = (src / "c_wavefront_opt_ir.c").read_text()
b2 = (src / "c_wavefront_opt_b2.h").read_text()
driver = Path("srcroot/tools/wavefront/wf_opt_b1_test.c").read_text()


def once(s, key, new):
    assert s.count(key) == 1, key
    return s.replace(key, new)


def before(s, key, insertion):
    return once(s, key, insertion + key)


# Make the real B2 column types visible to B1.
types = b2[b2.index("typedef struct WfOptSoAFunc"):b2.index("// 4. Per-Function")]
(dest / "c_wavefront_opt_b2.h").write_text(once(b2, types, ""))
one = b2[b2.index("            const WfOptFunc* const fn = &mod->funcs[fi];", b2.index("wf_b2_soa_build_from_mod")):
         b2.index("        }\n        if (!ok)", b2.index("wf_b2_soa_build_from_mod"))]
ir = before(ir, "static BUSTER_WF_OPT_SSA_COLD_OZ bool wf_opt_ssa_finalize_single_bb_slow(",
            types + '\n#include "columns.h"\n' + """
static __attribute__((noinline)) void stock_one(const WfOptModule* mod, WfOptSoAModule* out, uint32_t fi)
{
    bool ok = true;
""" + one + """
    if (!ok) abort();
}
""")

# A single contiguous block can publish straight from the builder's drafts.
for name, typ, source in [("insts", "WfOptInst", "draft_inst"), ("aux", "WfOptInstAux", "draft_aux")]:
    alloc = f"fn->{name} = ({typ}*)wf_opt_ir_arena_alloc(&mod->arena, (size_t)max_final * sizeof({typ}), 16u);"
    assert ir.count(alloc) == 2
    ir = ir.replace(alloc, alloc.replace("&mod->arena", "mode == DIRECT ? &b->scratch : &mod->arena"), 1)
    ir = once(ir, alloc, alloc.replace(f"= ({typ}*)", f"= mode == DIRECT ? b->{source} + b->bb_head[0] : ({typ}*)"))
    # Complex functions still need temporary per-block placement before renaming.
    # This scratch is rewound on every call to finalize.
    alloc = f"fn->{name} = ({typ}*)wf_opt_ir_arena_alloc(&mod->arena, (size_t)(max_final_insts + 4u) * sizeof({typ}), 16u);"
    ir = once(ir, alloc, alloc.replace(f"= ({typ}*)wf_opt_ir_arena_alloc(&mod->arena",
        f"= mode == DIRECT && fast_whole_contig ? b->{source} : "
        f"({typ}*)wf_opt_ir_arena_alloc(mode == DIRECT ? &b->scratch : &mod->arena"))
    copy = f"wf_opt_ssa_copy16_inline(fn->{name}, b->{source} + first, real_inst_count);"
    ir = once(ir, copy, "if (mode != DIRECT) " + copy)
    copy = f"memcpy(fn->{name}, b->{source}, (size_t)nd * sizeof({typ}));"
    ir = once(ir, copy, "if (mode != DIRECT) " + copy)
fast = "            const bool fast_whole_contig = (phi_count == 0u && undef_needed == 0u && b->all_contig_in_order);"
ir = before(once(ir, fast, ""), "            // O(1) finalized instruction exact count", fast + "\n")

# In step 7 map draft operand IDs to their final IDs as we write the columns.
# The same terminator and two-way phi fixups must now land on the columns.
key = "                        for (uint32_t fi = 0u; fi < out_i; fi += 1u)\n                        {\n                            WfOptInst* const inst = &fn->insts[fi];"
ir = before(ir, key, """                        if (mode == DIRECT)
                        {
                            WfOptSoAFunc* s = publish(fn_idx, fn, id_map, nd, sentinel, 3);
                            for (uint32_t k = 0; k < term_fix_cnt; ++k)
                            {
                                const WfOptBlock* block = &fn->blocks[term_fix[k].bb];
                                uint32_t i = block->inst_off + block->inst_count - 1;
                                s->op1[i] = term_fix[k].op1;
                                s->op2[i] = term_fix[k].op2;
                            }
                            for (uint32_t pid = 0; pid < phi_count; ++pid)
                                if (phis[pid].pred_count == 2)
                                {
                                    s->op0[phis[pid].final_id] = phis[pid].in0;
                                    s->op1[phis[pid].final_id] = phis[pid].in1;
                                }
                        }
                        else
                        {
""")
ir = before(ir, "                        for (uint32_t i = 0u; i < b->call_arg_count; i += 1u)\n                        {\n                            fn->call_args[i] = wf_opt_ssa_remap_bf",
            "                        }\n")
ir = before(ir, "                    if (has_addr_bb)\n                    {\n                        for (uint32_t fi",
            "                    if (mode == DIRECT && draft_is_identity) publish(fn_idx, fn, NULL, 0, 0, 2);\n")
ir = before(ir, "                mod->func_count += 1u;\n                if (out_fn_idx != NULL)",
            "                if (mode == DIRECT) publish(fn_idx, fn, NULL, 0, 0, b->ssa_read_count == 0 && b->bb_contig[0] ? 0 : 1);\n")
ir = before(ir, "    b->scratch.used = scratch_mark;\n    return ok;\n}\n\n// ---", """    if (ok && mode >= EARLY)
    {
        uint32_t fi = mod->func_count - 1;
        WfOptFunc* f = &mod->funcs[fi];
        if (mode == EARLY)
            publish(fi, f, NULL, 0, 0, 0);
        else if (mode == STOCK_EARLY)
            stock_one(mod, &cols, fi);
        else if (mode == RESTORE)
            restore_rows(mod, fi);
        else
        {
            f->insts = NULL;
            f->aux = NULL;
        }
    }
""")
ir = ir.replace("mode == DIRECT", "mode >= DIRECT").replace("mode != DIRECT", "mode < DIRECT")
(dest / "c_wavefront_opt_ir.c").write_text(ir)

driver = before(driver, "static WfEngine b1_eng;", '#include <buster/compiler/c_wavefront_opt_b2.h>\n#include "boundary.h"\n')
driver = once(driver, "ok = b1_fe_only ? true : b1_build_unit(&b1_eng, mod, ssa, out_stats);",
              "ok = boundary(mod, ssa, out_stats);")
driver = once(driver, "static bool b1_build_unit(WfEngine* eng,", "static __attribute__((noinline)) bool b1_build_unit(WfEngine* eng,")
Path("bin/columns.c").write_text(driver)
