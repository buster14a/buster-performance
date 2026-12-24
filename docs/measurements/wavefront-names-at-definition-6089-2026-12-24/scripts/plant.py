#!/usr/bin/env python3
# plant.py TREE NAME: one planted fault in a copy of C
import sys
R=sys.argv[1]+'/src/buster/compiler/'
F={
'lazy_body':('c_wavefront_lower.c','                wf_opt_own_names(eng, eng->tile->kind + base, eng->tile->data + base, ls.tok_len);\n',''),
'lazy_proto':('c_wavefront_lower.c','                    wf_opt_own_names(eng, lt->kind + base, lt->data + base, lp.tok_len);\n',''),
'late_member':('c_wavefront_opt_b1_common.c','BUSTER_UNLIKELY(wf_opt_struct_is_late(fc->eng, sid)) ?','false ?'),
'late_body':('c_wavefront_lower.c','    parse = parse && !wf_struct_is_late(eng, sid); // the names in it may be declared later, too\n',''),
'late_size':('c_wavefront_opt_b1_common.c',' || wf_opt_struct_is_late(eng, sid));',');'),
'not_back':('c_wavefront_always_inline.c','        (void)wf_opt_names_in_body(eng, names);\n    }\n#endif\n    eng->fn_at_bloom','    }\n#endif\n    eng->fn_at_bloom'),
'direction':('c_wavefront_opt.c','(next == 0u || !back) ? e : next','next == 0u ? e : next'),
'never_undone':('c_wavefront_opt.c','        wf_opt_swap_name_cold(eng, e);\n        s->name_own = e->under','        s->name_own = e->under'),
'later_mark':('c_wavefront_opt.c','latest_name_log > eng->opt->store.name_mark;','latest_name_log > eng->opt->store.name_at;'),
'always_near':('c_wavefront_opt.c','if (fn != NULL && distance > fn->tok_count / BUSTER_WF_OPT_NAME_TOKENS)','if (fn != NULL && distance > 0x7fffffffu)'),
'stale_structs':('c_wavefront_opt.c','        memset(opt->struct_from, 0, ((size_t)s->late_sid + 1u) * sizeof(uint32_t));\n',''),
'stale_entries':('c_wavefront_opt.c','        s->name_count = 0u;\n        s->name_at = 0u;\n','        s->name_at = 0u;\n'),
'stale_own':('c_wavefront_opt.c','        s->name_mark = 0u;\n        s->name_own = 0u;\n',''),
'stale_idents':('c_wavefront_opt.c','                opt->ident_meta[opt->dirty_idents[i]] = (WfOptIdentMeta){ 0 };\n','                (void)0;\n'),
'own_name':('c_wavefront_opt.c','        wf_opt_own_name_cold(eng, fn->name_id);\n',''),
}
f,a,b=F[sys.argv[2]]; s=open(R+f).read(); assert s.count(a)==1,(sys.argv[2],s.count(a)); open(R+f,'w').write(s.replace(a,b))
