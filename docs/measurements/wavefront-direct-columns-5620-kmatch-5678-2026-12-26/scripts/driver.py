"""SQLite cross-check on 64f3782a. Both modes retain rows and call the same consumers."""
from pathlib import Path

src = Path("driver/src/buster/compiler")
dest = Path("bin/current/buster/compiler")
dest.mkdir(parents=True, exist_ok=True)
original = (src / "c_wavefront_opt_b2.h").read_text()
cc = Path("driver/tools/wavefront/wf_opt_cc.c").read_text()
columns = Path("scripts/columns.h").read_text()
start = original.index("static inline bool wf_b2_soa_build_func(")
end = original.index("// Materialize native", start)
old = original[start:end]
name = "wf_b2_soa_build_func"
assert original.count(name+"(") == 2
vector = columns[columns.index("static inline __m512i even_qwords"):columns.index("static __attribute__((noinline)) WfOptSoAFunc* publish")]
tail = columns[columns.index("    uint32_t t = p - n;"):columns.index("    return s;")]
# Keep sizing, home types and the additional branch temporaries from this revision.
fast = old[:old.index("    sf->op =")] + """
    const size_t p = alloc_n;
    const uint32_t n = ni;
    uint8_t* mem = wf_opt_ir_arena_alloc(arena, 32u*p, 64u);
    if (mem == NULL) return false;
    WfOptSoAFunc* s = sf;
    s->op = mem;
    s->ty = mem+p;
    s->flags = (void*)(mem+2*p);
    s->op0 = (void*)(mem+4*p);
    s->op1 = (void*)(mem+8*p);
    s->op2 = (void*)(mem+12*p);
    s->imm_u64 = (void*)(mem+16*p);
    s->alias_id = (void*)(mem+24*p);
    s->meta = (void*)(mem+28*p);
    write_columns(s, fn->insts, fn->aux, n, NULL, 0, 0);
""" + tail + old[old.index("        for (uint32_t h = 0u; h < nh;"):old.index("        for (uint32_t i = ni;")] + """
    return ok;
}
"""
wrapper = r"""
static int column_arm;
static unsigned checked_functions;
static unsigned checked_insts;
static bool wf_b2_soa_build_func(WfOptIrArena* arena, const WfOptFunc* fn, WfOptSoAFunc* sf)
{
    if (column_arm == 0) return stock_columns(arena,fn,sf);
    if (!fast_columns(arena,fn,sf)) return false;
    if (column_arm == 2) {
        size_t used = arena->used;
        WfOptSoAFunc ref;
        if (!stock_columns(arena,fn,&ref) || ref.inst_count != sf->inst_count || ref.inst_pad != sf->inst_pad ||
            ref.val_pad != sf->val_pad || ref.val_count != sf->val_count || ref.home_count != sf->home_count ||
            ref.base_fn != sf->base_fn || ref.block_count != sf->block_count) __builtin_trap();
#define VERIFY_COL(field) if (memcmp(sf->field,ref.field,ref.val_pad*sizeof(*sf->field))) __builtin_trap()
        VERIFY_COL(op); VERIFY_COL(ty); VERIFY_COL(flags); VERIFY_COL(op0); VERIFY_COL(op1); VERIFY_COL(op2);
        VERIFY_COL(imm_u64); VERIFY_COL(alias_id); VERIFY_COL(meta);
#undef VERIFY_COL
        ++checked_functions;
        checked_insts += sf->inst_count;
        arena->used = used;
    }
    return true;
}
"""
stock = old.replace(name, "stock_columns")
fast = fast.replace(name, "fast_columns")
both = (stock + fast).replace("static inline bool", "static __attribute__((noinline)) bool")
(dest / "c_wavefront_opt_b2.h").write_text(original[:start] + vector + both + wrapper + original[end:])
loop = "    for (int i = 1; i < argc; i += 1)"
assert cc.count(loop) == cc.count("                    _exit(0);") == 1
cc = cc.replace(loop, """    if (argc < 2 || strncmp(argv[1], "--col=", 6)) return 2;
    column_arm = argv[1][6] - '0';
    if (column_arm < 0 || column_arm > 2) return 2;
    for (int i = 2; i < argc; i += 1)""")
cc = cc.replace("                    _exit(0);", r"""                    if (column_arm == 2) {
                        if (checked_functions == 0) __builtin_trap();
                        fprintf(stderr, "checked %u conversions and %u instructions\n",checked_functions,checked_insts);
                    }
                    _exit(0);""")
Path("bin/current/driver.c").write_text(cc)
