# vary.py TREE: lets the tree's buster-wf-opt vary placement (WF_PROTO_GAPS) and stores without a purpose (WF_PROTO_STORES) by a seed, as the record's prototype does
import sys
T=sys.argv[1]
def edit(f,pairs):
    p=T+'/'+f; s=open(p).read()
    for a,b in pairs:
        assert s.count(a)==1,(f,s.count(a),a[:120]); s=s.replace(a,b)
    open(p,'w').write(s)
import subprocess,glob
f=[x for x in glob.glob(T+'/src/buster/compiler/c_wavefront_opt*.c') if 'const uint32_t start = (eng->text_used + 15u) & ~15u;' in open(x).read()]
f=[x[len(T)+1:] for x in f]; print(f); assert len(f)==1
s=open(T+'/'+f[0]).read(); i=s.index('static bool wf_opt_codegen_fn('); j=s.rindex('\n\n',0,i)+2
s=s[:j]+'''static uint32_t wf_cnt_number(const char* name)
{
    free(malloc(1u)); // starts glibc, which has the environment
    const char* const v = getenv(name);
    return v != NULL ? (uint32_t)strtoul(v, NULL, 10) : 0u;
}

'''+s[j:]
open(T+'/'+f[0],'w').write(s)
edit(f[0],[('        const uint32_t start = (eng->text_used + 15u) & ~15u;\n','''        static uint32_t cnt_gap_of = 0u;
        cnt_gap_of += 1u;
        const uint32_t cnt_seed = wf_cnt_number("WF_PROTO_GAPS");
        const uint32_t cnt_gap = cnt_seed != 0u ? (uint32_t)(((uint64_t)(cnt_gap_of * 2u + 1u) * (cnt_seed * 2u + 1u) * UINT64_C(0x9E3779B97F4A7C15)) >> 62) : 0u;
        const uint32_t start = ((eng->text_used + 15u) & ~15u) + cnt_gap * 16u;
''')])
edit('src/buster/compiler/c_wavefront_opt_emit.c',[('''    uint32_t pushes;        // the callee-saved registers the prologue pushes
''','''    uint32_t pushes;        // the callee-saved registers the prologue pushes
    uint32_t cnt_stores;
    uint32_t cnt_stores_at;
'''),('''    wf_ke_align_stack(e);
    if (e->hidden)
''','''    wf_ke_align_stack(e);
    for (uint32_t k = 0u; k < e->cnt_stores; k += 1u)
    {
        wf_ke_store(e, 8u, BUSTER_WF_EMIT_RBP, BUSTER_WF_EMIT_RBP, -(int32_t)e->cnt_stores_at + 8 * (int32_t)k);
    }
    if (e->hidden)
'''),('''        e.frame = e.pairs;
''','''        e.frame = e.pairs;
        const char* const cnt_seed = getenv("WF_PROTO_STORES");
        const uint32_t cnt_of = cnt_seed != NULL ? (uint32_t)strtoul(cnt_seed, NULL, 10) : 0u;
        e.cnt_stores = cnt_of != 0u ? (uint32_t)(((uint64_t)(fn->sym_id * 2u + 1u) * (cnt_of * 2u + 1u) * UINT64_C(0xD6E8FEB86659FD93)) >> 62) : 0u;
        e.frame += cnt_of != 0u ? 32u : 0u;
        // Or so many stores in one function alone.
        const char* const cnt_only = getenv("WF_PROTO_FUNC");
        const WfOptSymbol* const cnt_sym = &mod->syms[fn->sym_id];
        if (cnt_only != NULL && strlen(cnt_only) == cnt_sym->name_len && memcmp(cnt_only, mod->str_pool + cnt_sym->name_off, cnt_sym->name_len) == 0)
        {
            const char* const cnt_n = getenv("WF_PROTO_FUNC_STORES");
            e.cnt_stores = cnt_n != NULL ? (uint32_t)strtoul(cnt_n, NULL, 10) : 0u;
            e.frame += (e.cnt_stores * 8u + 15u) & ~15u;
        }
        e.cnt_stores_at = e.frame;
''')])
