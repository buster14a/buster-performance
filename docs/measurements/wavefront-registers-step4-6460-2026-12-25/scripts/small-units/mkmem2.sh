#!/bin/bash
# mkmem.sh TREE OUT: a driver that says for each function what B2's arena holds at most in B2 and in the emission
S=/tmp/claude-0/s/038137940478/scratchpad/step4; W=/dev/shm/memck; rm -rf $W; mkdir -p $W/build; (cd $1; git ls-files -z build.sh src tools cmake | xargs -0 cp --parents -t $W 2>/dev/null); python3 - <<'E'
p='/dev/shm/memck/src/buster/compiler/c_wavefront_opt_ir.c'; s=open(p).read()
i=s.index('void* wf_opt_ir_arena_alloc(WfOptIrArena* arena, size_t bytes, size_t align)'); a=s.rindex('\n\n',0,i)+2
s=s[:a]+'static size_t mk_peak;\nstatic const void* mk_arena;\n'+s[a:]
k=s.count('        if (capped > arena->high_water)\n'); assert k==1,k
s=s.replace('        if (capped > arena->high_water)\n','        if ((const void*)arena == mk_arena && arena->used > mk_peak) mk_peak = arena->used;\n        if (capped > arena->high_water)\n')
open(p,'w').write(s)
p='/dev/shm/memck/src/buster/compiler/c_wavefront_opt_codegen.c'; s=open(p).read()
def rep(a,b):
    global s
    assert s.count(a)==1,(s.count(a),a[:90]); s=s.replace(a,b)
i=s.index('static bool wf_opt_codegen_fn('); j=s.rindex('\n\n',0,i)+2
s=s[:j]+'''static long mk_sys(long n, long a, long b, long c) { long r; __asm__ volatile("syscall" : "=a"(r) : "a"(n), "D"(a), "S"(b), "d"(c) : "rcx", "r11", "memory"); return r; }
static void mk_say(const char* what, unsigned long long a, unsigned long long b, unsigned long long c, unsigned long long d)
{
    char l[160]; uint32_t n = 0u; for (; *what; what++) l[n++] = *what;
    unsigned long long x[4] = { a, b, c, d }; for (int k = 0; k < 4; k++) { unsigned long long v = x[k]; char g[24]; uint32_t m = 0u; do { g[m++] = (char)('0' + v % 10u); v /= 10u; } while (v); l[n++] = ' '; while (m) l[n++] = g[--m]; }
    l[n++] = '\\n'; mk_sys(1, 2, (long)l, n);
}

'''+s[j:]
rep('''        if (!wf_b2_soa_build_func(&cg->mod.arena, ir, &soa) ||
            !wf_b2_soa_run_func(&cg->b2, &soa, built, WF_B2_K_ALL, verify, &b2))
''','''        mk_arena = &cg->b2.arena; mk_peak = 0u;
        const bool mk_ok = wf_b2_soa_build_func(&cg->mod.arena, ir, &soa) && wf_b2_soa_run_func(&cg->b2, &soa, built, WF_B2_K_ALL, verify, &b2);
        mk_say("FN", ir->inst_count, b2.vmop_count, mk_peak, cg->b2.arena.used); mk_peak = 0u;
        if (!mk_ok)
''')
rep('''        else if (verify)
        {
            // Not before K-Emit''','''        else if (mk_say("EM", mk_peak, cg->b2.arena.used, 0u, 0u), verify)
        {
            // Not before K-Emit''')
rep('            const WfOptEncResult r = wf_opt_enc_job(&job, &enc);\n','            const WfOptEncResult r = wf_opt_enc_job(&job, &enc);\n            mk_say("EN", mk_peak, emit.op_count, 0u, 0u);\n')
i=s.index('static long mk_sys('); j=s.index('static bool wf_opt_codegen_fn('); t=s[i:j]; s=s[:i]+s[j:]
i=s.index('static bool wf_opt_codegen_begin('); s=s[:i]+t+s[i:]
rep('        wf_opt_codegen_advise_b2_huge(cg, (size_t)eng->opt->store.tok_longest * 320u);\n','        wf_opt_codegen_advise_b2_huge(cg, (size_t)eng->opt->store.tok_longest * 320u);\n        mk_say("UN", eng->opt->store.tok_longest, eng->opt->store.tok_kind_used, cg->mod.sym_cap, eng->ident_count);\n')
open(p,'w').write(s)
E
bash $S/build-loose.sh $W $2 2>&1 | grep error -A3 | head -5
