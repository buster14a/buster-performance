#!/usr/bin/env python3
# namecheck.py TREE: patches TREE so that every identifier of every stored body is compared: what it means when the body is stored, and when it is read.
import sys
R=sys.argv[1]+'/src/buster/compiler/'
H=r'''
// A check for buster#6089, not for main.
typedef struct NkName NkName;
struct NkName { uint64_t bind; uint32_t id, opt_ty, tag; uint16_t ex, proto; uint8_t complete, unproto; };
static NkName* nk; static size_t nk_used, nk_cap; static size_t* nk_first; static uint32_t nk_fns; static uint64_t nk_seen, nk_bad, nk_moved;
static uint8_t nk_struct_state(const WfEngine* eng, uint32_t ty)
{
    const uint32_t sid = (ty & BUSTER_WF_TY_SID_MASK) >> BUSTER_WF_TY_ID_SHIFT;
    uint8_t r = 2u; // no struct
    if ((ty & (BUSTER_WF_TY_STRUCT | BUSTER_WF_TY_VOID | BUSTER_WF_TY_ARRAY)) == BUSTER_WF_TY_STRUCT && sid != 0u && sid <= eng->struct_count)
    {
        r = ((eng->structs[sid].complete & 1u) != 0u || eng->structs[sid].has_lazy) && !wf_opt_struct_is_late(eng, sid);
    }
    return r;
}
static NkName nk_state(const WfEngine* eng, uint32_t id)
{
    NkName r = { .id = id, .bind = eng->binds[id], .opt_ty = eng->opt->ident_meta[id].opt_ty, .tag = eng->tag_struct_id[id], .ex = (uint16_t)(eng->ident_ty_extra[id] & BUSTER_WF_IDENT_TY_MASK), .proto = eng->fn_proto_idx[id] };
    r.complete = r.bind == 0u ? 2u : nk_struct_state(eng, wf_val_type(r.bind));
    if (r.tag != 0u && wf_tag_struct_sid_value(r.tag) != 0u) { r.complete |= (uint8_t)(nk_struct_state(eng, BUSTER_WF_TY_STRUCT | wf_tag_struct_sid_value(r.tag) << BUSTER_WF_TY_ID_SHIFT) << 4); }
    r.unproto = wf_bind_sym_kind(r.bind) == WF_SYM_FUNC && (r.proto != 0u ? eng->lazy_protos[r.proto].tok_len == 0u : wf_opt_is_unprototyped(eng, r.bind));
    return r;
}
static void nk_store(const WfEngine* eng)
{
    const WfOptUnitStore* const s = &eng->opt->store; const uint32_t fi = s->fn_count - 1u; const WfOptFnDesc* const fn = &s->fns[fi];
    if (fi + 2u > nk_fns) { nk_fns = (fi + 2u) * 2u; nk_first = (size_t*)realloc(nk_first, nk_fns * sizeof(size_t)); }
    if (fi == 0u) { nk_used = 0u; }
    if (nk_first[fi] == nk_used || fi == 0u || nk_first[fi + 1u] != nk_used || 1) { nk_first[fi] = fi == 0u ? 0u : nk_first[fi]; nk_used = nk_first[fi]; }
    for (uint32_t part = 0u; part < 2u; part += 1u)
    {
        const bool params = part == 1u; if (params && (fn->flags & BUSTER_WF_OPT_FN_PARAMS_LAZY) == 0u) { continue; }
        const uint8_t* const k = params ? eng->lazy_tok_k + fn->param_off : s->tok_kind + fn->tok_off; const uint32_t* const d = params ? eng->lazy_tok_d + fn->param_off : s->tok_data + fn->data_off; const uint32_t n = params ? fn->nparams : fn->tok_count;
        for (uint32_t i = 0u; i < n; i += 1u)
        {
            if (k[i] == WF_TOK_IDENT && d[i] != 0u && d[i] <= eng->ident_count)
            {
                if (nk_used == nk_cap) { nk_cap = nk_cap == 0u ? 1u << 16 : nk_cap * 2u; nk = (NkName*)realloc(nk, nk_cap * sizeof(*nk)); }
                nk[nk_used++] = nk_state(eng, d[i]);
            }
        }
    }
    nk_first[fi + 1u] = nk_used;
}
static void nk_read(const WfEngine* eng, const WfOptFnDesc* fn)
{
    const uint32_t fi = (uint32_t)(fn - eng->opt->store.fns);
    // Before the first reading: a body may declare a function that is new, which stays declared.
    static uint8_t* nk_done; static uint32_t nk_done_cap;
    if (fi >= nk_done_cap) { nk_done = (uint8_t*)realloc(nk_done, (fi + 1u) * 2u); memset(nk_done + nk_done_cap, 0, (fi + 1u) * 2u - nk_done_cap); nk_done_cap = (fi + 1u) * 2u; }
    if (nk_done[fi] != 0u) { return; }
    nk_done[fi] = 1u;
    for (size_t i = nk_first[fi]; i < nk_first[fi + 1u]; i += 1u)
    {
        const NkName a = nk[i]; const NkName b = nk_state(eng, a.id); nk_seen += 1u;
        const uint32_t ka = wf_bind_sym_kind(a.bind), kb = wf_bind_sym_kind(b.bind); const bool fa = ka == WF_SYM_FUNC, fb = kb == WF_SYM_FUNC;
        const bool ta = ka == WF_SYM_ENUM_CONST || wf_bind_is_fast(a.bind);
        const char* why = NULL;
        if ((a.bind == 0u) != (b.bind == 0u)) { why = a.bind == 0u ? "bound only later" : "unbound"; }
        else if (fa != fb || (ka == WF_SYM_TYPEDEF) != (kb == WF_SYM_TYPEDEF)) { why = "another kind"; }
        else if (wf_val_type(a.bind) != wf_val_type(b.bind)) { why = "another type"; }
        else if (ta && a.bind != b.bind) { why = "another constant"; }
        else if (fa && a.unproto != b.unproto) { why = "prototype"; }
        else if (a.ex != b.ex) { why = "qualifiers"; }
        else if (!fa && a.opt_ty != b.opt_ty && a.opt_ty != 0u) { why = "optimizer's type"; }
        else if (a.tag != b.tag && !(a.tag == 0u && b.tag != 0u)) { why = "tag"; }
        else if (a.tag == 0u && b.tag != 0u) { why = "tag declared by a late body"; }
        else if (a.complete != b.complete) { why = "completion"; }
        nk_moved += a.bind != b.bind;
        if (why != NULL) { nk_bad += 1u; if (true) { fprintf(stderr, "nk: %.*s in %.*s: %s (%llx %llx, ty %x %x, tag %x %x, complete %x %x)\n", (int)eng->ident_str_len[a.id], (const char*)wf_ident_ptr(eng, a.id), (int)eng->ident_str_len[fn->name_id], (const char*)wf_ident_ptr(eng, fn->name_id), why, (unsigned long long)a.bind, (unsigned long long)b.bind, a.opt_ty, b.opt_ty, a.tag, b.tag, a.complete, b.complete); } }
    }
}
'''
p=R+'c_wavefront_opt.c'; t=open(p).read()
def sub(a,b,n=1):
    global t
    assert t.count(a)>=1,a[:100]; t=t.replace(a,b,n)
sub('// Notes the identifiers among the N tokens at KINDS',H+'\n// Notes the identifiers among the N tokens at KINDS')
sub('''    s->fns[s->fn_count - 1u].name_mark = s->name_count;
''','''    s->fns[s->fn_count - 1u].name_mark = s->name_count;
    if (true) { nk_store(eng); }
''')
sub('''    (void)wf_opt_names_for(eng, fn->fn_index);
    const bool strict''','''    (void)wf_opt_names_for(eng, fn->fn_index);
    if (true) { nk_read(eng, fn); }
    const bool strict''')
sub('        // Finalize capture telemetry stats (Opt-1.2).\n','        if (true) { fprintf(stderr, "nk: %llu names read, %llu differ, %llu bindings with other bits\\n", (unsigned long long)nk_seen, (unsigned long long)nk_bad, (unsigned long long)nk_moved); nk_seen = nk_bad = nk_moved = 0u; }\n        // Finalize capture telemetry stats (Opt-1.2).\n')
t='#include <stdlib.h>\n'+t
open(p,'w').write(t)
p=R+'c_wavefront_opt_codegen.c'; t=open(p).read()
a='    // B1 writes parameters into the tile, which may still be a body in the store.\n'
assert t.count(a)==1; t=t.replace(a,'    nk_read(eng, fn);\n'+a); open(p,'w').write(t); print('namecheck, codegen_read')
