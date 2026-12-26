# arm.py TREE ARM...: changes a copy of the tree for one idea each
import sys
T=sys.argv[1]+'/'
def rep(f,a,b,k=1):
    p=T+f; s=open(p).read(); assert s.count(a)==k,(f,s.count(a),a[:100]); open(p,'w').write(s.replace(a,b))
CG='src/buster/compiler/c_wavefront_opt_codegen.c'; OPT='src/buster/compiler/c_wavefront_opt.c'; B1='src/buster/compiler/c_wavefront_opt_b1_common.c'; DR='tools/wavefront/wf_opt_cc.c'; PP='src/buster/compiler/c_wavefront_pp.c'
for a in sys.argv[2:]:
    if a=='b2': # huge pages for B2 by the function's own rows; by the longest list of tokens only while nothing is touched
        rep(CG,'        wf_opt_codegen_advise_b2_huge(cg, (size_t)eng->opt->store.tok_longest * 320u);\n','        if (cg->b2.arena.high_water == 0u)\n        {\n            wf_opt_codegen_advise_b2_huge(cg, (size_t)eng->opt->store.tok_longest * 320u);\n        }\n')
        rep(CG,'wf_opt_codegen_advise_b2_huge(cg, (size_t)ir->inst_count * 640u);','wf_opt_codegen_advise_b2_huge(cg, (size_t)ir->inst_count * 256u);')
    elif a=='tok': # no huge pages for the tokens of a batch; a unit of 1 MB and more still gets them
        rep(OPT,'const bool use_huge = eng->use_dense_huge || eng->lazy_static_fns;','const bool use_huge = (eng->use_dense_huge && !eng->batch_mode) || eng->lazy_static_fns;')
        rep(DR,'!wf_opt_init_cold(&eng, &wf_opt_ctx, &cfg))','!(eng.batch_mode = in_count > 1u, wf_opt_init_cold(&eng, &wf_opt_ctx, &cfg)))')
    elif a=='sym': # room for as many symbols as a small unit can have
        rep(B1,'(tok_tot >> 7) + 3584u, fn_cnt + 32u,','(tok_tot >> 7) + (tok_tot < 13312u ? 256u + (tok_tot >> 2) : 3584u), fn_cnt + 32u,')
    else: raise SystemExit('no such arm '+a)
