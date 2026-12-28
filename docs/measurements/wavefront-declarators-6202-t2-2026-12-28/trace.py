# trace.py TREE: adds a printer of every local binding, member and file-scope name with its whole type
import sys,re
t=sys.argv[1]; p=t+'/src/buster/compiler/lower.c'; s=open(p).read()
pr=r'''
#include <stdio.h>
BUSTER_WF_PRESERVE_COLD static bool wf_fn_typedef_sig_cold(WfEngine* eng, uint32_t fn_ty, uint32_t* out_ret, uint32_t* ptys, uint32_t* idents, uint32_t* out_n, bool* out_var);
static uint32_t dbg_type(WfEngine* eng, WfType t, char* b, uint32_t n, uint32_t cap, uint32_t depth)
{
#define DBG(...) do { if (n < cap) n += (uint32_t)snprintf(b + n, cap - n, __VA_ARGS__); } while (0)
    const uint32_t q = wf_type_own_quals(eng, t.code);
    if (q) DBG("q%x ", q);
    if (depth > 12u) DBG("...");
    else if (wf_type_is_array(t) && wf_ty_arr_id(t.word) != 0u)
    {
        const uint32_t c = eng->arr_info[wf_ty_arr_id(t.word)].elem_count;
        DBG("[%s%d]", wf_type_array_has_none(eng, t) ? "none " : "", (int)(wf_count_varies(c) ? c & 0x80000fffu : c));
        n = dbg_type(eng, wf_type_element(eng, t), b, n, cap, depth + 1u);
    }
    else if (wf_ty_is_fn_type(t.word))
    {
        uint32_t ret = 0u, ptys[BUSTER_WF_MAX_PARAMS], ids[BUSTER_WF_MAX_PARAMS], np = 0u; bool var = false;
        const bool ok = wf_fn_typedef_sig_cold(eng, t.word, &ret, ptys, ids, &np, &var);
        DBG("fn%s(", ok ? "" : "?");
        for (uint32_t i = 0u; i < np; i += 1u) { n = dbg_type(eng, wf_type_make(ptys[i], (WfTypeCode)(ids[i] >> BUSTER_WF_PARAM_CODE_SHIFT)), b, n, cap, depth + 1u); DBG(","); }
        DBG("%s)", var ? "..." : "");
        n = dbg_type(eng, wf_type_result(eng, t), b, n, cap, depth + 1u);
    }
    else if (wf_type_is_pointer(t)) { DBG("*"); n = dbg_type(eng, wf_type_target(eng, t), b, n, cap, depth + 1u); }
    else DBG("%06x k%d a%u", t.word, (int)wf_type_kind(eng, t), wf_type_alignment(eng, t));
    return n;
}
static void dbg_line(WfEngine* eng, const char* what, uint32_t id, uint32_t x, uint32_t word, uint32_t code)
{
    char b[4096]; b[0] = 0; const bool f = eng->failed;
    if (!f) (void)dbg_type(eng, wf_type_make(word, (WfTypeCode)code), b, 0u, sizeof(b), 0u);
    fprintf(stderr, "%s %.*s %x %s\n", what, (int)eng->ident_str_len[id], (const char*)wf_ident_ptr(eng, id), x, b);
    eng->failed = f;
}
'''
m=re.search(r'#define BUSTER_WF_PARAM_CODE_SHIFT|wf_param_pack\(uint32_t[^{]*\{[^}]*\}',open(t+'/src/buster/compiler/engine.h').read())
a='static inline __attribute__((always_inline)) void wf_bind_push(WfEngine* eng, uint32_t ident_id, WfBind nb, WfTypeCode code)\n{\n'
assert s.count(a)==1
s=s.replace(a,pr+a+'    if (ident_id != 0u) dbg_line(eng, "local", ident_id, wf_bind_sym_kind(nb), wf_val_type(nb), wf_bind_sym_kind(nb) == WF_SYM_FUNC ? code : code);\n')
a='uint32_t byte_off, uint32_t field_type, WfTypeCode field_code)\n{\n'
i=s.index('static void wf_member_insert(WfEngine* eng'); j=s.index(a,i)+len(a)
s=s[:j]+'    dbg_line(eng, "member", field_id, struct_id << 16 | byte_off, field_type, field_code);\n'+s[j:]
s=s.replace('#include <','#include <',1)
k=s.index('// Puts code in place of that of identifier') if '// Puts code in place of that of identifier' in s else 0
s=s[:k]+'static void dbg_line(WfEngine* eng, const char* what, uint32_t id, uint32_t x, uint32_t word, uint32_t code);\n'+s[k:]
open(p,'w').write(s)
u=t+'/src/buster/compiler/unit.c'; s=open(u).read()
a='    const bool built = !eng->failed && wf_build_elf(eng);'
assert s.count(a)==1
s=s.replace(a,'    for (uint32_t id = 1u; id <= eng->ident_count; id += 1u) { const WfBind b = eng->binds[id]; const uint32_t k = wf_bind_sym_kind(b); if (b != 0u && (k == WF_SYM_FUNC || k == WF_SYM_TYPEDEF || k == WF_SYM_TLS || (k >= WF_SYM_GLOBAL_DATA && k <= WF_SYM_GLOBAL_BSS)) && eng->fn_proto_idx[id] == 0u) dbg_line(eng, "file", id, k, wf_val_type(b), wf_ident_code(eng, id)); }\n'+a)
open(u,'w').write(s)
