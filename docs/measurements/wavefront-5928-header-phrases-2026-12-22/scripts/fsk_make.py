# fsk_make.py OUTDIR: a copy of the current tree that reads instructions, cycles and mispredicts around every file-scope declaration, by kind, and around the parts of the fast path.
import shutil,sys,os
R='/home/user/buster'; O=sys.argv[1]; shutil.rmtree(O,ignore_errors=True); os.makedirs(O)
for d in 'src','tools': shutil.copytree(R+'/'+d,O+'/'+d)
C=O+'/src/buster/compiler/'
h=open(R+'/build/ceiling/src/fsk.h').read()
h=h.replace('static uint64_t fsk_done, fsk_learn;','''static uint64_t fsk_done, fsk_learn;
enum { FSP_OTHER, FSP_PREFIX, FSP_TAIL, FSP_LIST, FSP_N };
static const char* const fsp_names[FSP_N] = { "second tier", "learn prefix", "learn tail", "learn list" };
static uint64_t fsp_v[FSP_N][3], fsp_n[FSP_N], fsp_z[FSP_N][3], fsp_ok, fsk_runs;''')
h=h.replace('static __attribute__((noinline)) void fsk_init(void)','''static __attribute__((noinline)) void fsp_in(uint32_t k) { for (uint32_t i = 0; i < 3; i++) fsp_z[k][i] = fsk_rd(i); }
static __attribute__((noinline)) void fsp_out(uint32_t k) { for (uint32_t i = 0; i < 3; i++) { const int64_t d = (int64_t)(fsk_rd(i) - fsp_z[k][i] - fsk_ovh[i]); fsp_v[k][i] += d > 0 ? (uint64_t)d : 0u; } fsp_n[k]++; }
static __attribute__((noinline)) void fsk_init(void)''',1)
h=h.replace('fprintf(stderr, "FSK\\tALL','for (uint32_t k = 0; k < FSP_N; k++) if (fsp_n[k]) fprintf(stderr, "FSP\\t%s\\t%lu\\t0\\t%lu\\t%lu\\t%lu\\n", fsp_names[k], fsp_n[k], fsp_v[k][0], fsp_v[k][1], fsp_v[k][2]);\n        fprintf(stderr, "FSPX\\truns %lu second_ok %lu\\n", fsk_runs, fsp_ok);\n        fprintf(stderr, "FSK\\tALL',1)
open(C+'fsk.h','w').write(h)
def edit(f,reps):
    s=open(f).read()
    for a,b,n in reps:
        if s.count(a)!=n: sys.exit('%s: %d of %d: %s'%(f,s.count(a),n,a[:90]))
        s=s.replace(a,b)
    open(f,'w').write(s)
edit(O+'/tools/wavefront/wf_cc.c',[('                    _exit(0);\n','                    { fsk_report(&eng); _exit(0); }\n',2)])
edit(C+'c_wavefront.c',[('    if (eng->lazy_proto_count != 0u)\n    {\n        uint16_t* const restrict fpi','    if (eng->lazy_proto_count != 0u)\n    {\n        fsk_unit_end(eng);\n        uint16_t* const restrict fpi',1)])
s=open(C+'c_wavefront_lower.c').read()
def rep(a,b,n=1):
    global s
    if s.count(a)!=n: sys.exit('lower: %d of %d: %s'%(s.count(a),n,a[:90]))
    s=s.replace(a,b)
rep('#include <buster/compiler/c_wavefront_decl_phrase.c>','#include "fsk.h"\n#include <buster/compiler/c_wavefront_decl_phrase.c>')
rep('static void wf_flush_queued_fns(WfEngine* eng);\n','static void fsk_flush_in(void);\nstatic void fsk_flush_out(void);\nstatic void wf_flush_queued_fns(WfEngine* eng);\n')
i=s.index('static void wf_flush_queued_fns(WfEngine* eng)\n{'); j=s.index('    if (n != 0u)\n    {\n',i)+len('    if (n != 0u)\n    {\n'); s=s[:j]+'        fsk_flush_in();\n'+s[j:]
a='        eng->cur_param_kr_float_mask = 0u;\n    }\n}\n'; j=s.index(a,i); s=s[:j]+'        eng->cur_param_kr_float_mask = 0u;\n        fsk_flush_out();\n    }\n}\n'+s[j+len(a):]
rep('                    p = wf_fs_phrase_run(eng, p, safe_limit, count);\n','                    fsk_eng = eng;\n                    fsk_begin(p);\n                    fsk_kind = FSK_RUN;\n                    p = wf_fs_phrase_run(eng, p, safe_limit, count);\n                    fsk_kind = FSK_RUN;\n                    fsk_runs++;\n                    fsk_close(p);\n')
i=s.index('                const uint8_t k0 = kinds[p];\n                if (k0 == WF_TOK_SEMI)\n'); s=s[:i]+'                fsk_eng = eng;\n                fsk_begin(p);\n'+s[i:]
i=s.index('                    const uint32_t tid = datas[p + 2u];\n                    const uint32_t nid = datas[p + 3u];\n                    uint32_t sid = eng->tag_struct_id[tid];'); s=s[:i]+'                    fsk_kind = FSK_TD_FAST;\n'+s[i:]
rep('                    WfSlowDecl sd = { .p = p };\n','                    WfSlowDecl sd = { .p = p };\n                    fsk_kind = fsk_slow_kind(kinds, p);\n')
i=s.index('                                        if (np != 0u)\n                                        {\n                                            p = np;'); k=len('                                        if (np != 0u)\n                                        {\n'); s=s[:i+k]+'                                            fsk_kind = FSK_INLINE;\n'+s[i+k:]
rep('                                        if (BUSTER_LIKELY(deferred_ok))\n                                        {\n','                                        if (BUSTER_LIKELY(deferred_ok))\n                                        {\n                                            fsk_kind = (f_ok ? FSK_PROTO : FSK_PROTO_SLOWSPEC) + (has_trailing_meta ? 1 : 0);\n')
i=s.index('                    uint32_t nparams = 0u;\n                    uint32_t p64_mask = 0u;\n                    bool is_variadic = false;\n                    bool has_special_param = false;\n                    bool record_sig = false;\n                    bool kr_definition = false;'); s=s[:i]+'                    fsk_kind = pk_after == WF_TOK_LBRACE ? FSK_FNDEF : FSK_PROTO_FULL;\n'+s[i:]
i=s.index('                if (BUSTER_UNLIKELY(base_ty != spec_ty))\n                {\n                    p = wf_lower_global_decl_slow('); s=s[:i]+'                fsk_kind = FSK_OBJ;\n'+s[i:]
i=s.index('            if (eng->qfn_count != 0u)\n            {\n                wf_flush_queued_fns(eng);\n            }\n            if (eng->mop_count != 0u'); s=s[:i]+'            if (fsk_open) fsk_close(p);\n\n'+s[i:]
open(C+'c_wavefront_lower.c','w').write(s)
s=open(C+'c_wavefront_decl_phrase.c').read()
import re
def around(call,k,extra=''):
    global s
    m=re.search(r'^( *)((?:\w+ = )?'+re.escape(call)+r'\([^;]*\);)\n',s,re.M)
    if not m: print('no call of',call); return
    s=s[:m.start()]+'%sfsp_in(%s);\n%s%s\n%sfsp_out(%s);%s\n'%(m.group(1),k,m.group(1),m.group(2),m.group(1),k,extra)+s[m.end():]
around('wf_fs_listed_decl','FSP_OTHER',' fsp_ok += next != 0u;'); around('wf_fs_learn_phrase','FSP_PREFIX'); around('wf_fs_learn_tail_cold','FSP_TAIL'); around('wf_attr_memo_learn_cold','FSP_LIST',' fsk_learn++;')
s=s.replace('    while (next != 0u && next < limit);','    while ((next != 0u ? (fsk_done++, true) : false) && next < limit);')
open(C+'c_wavefront_decl_phrase.c','w').write(s)
