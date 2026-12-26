#!/bin/bash
# lvc.sh TREE OUT: a driver that solves each joined function again with the general solver and compares the rows
S=/tmp/claude-0/s/038137940478/scratchpad/step4; W=/dev/shm/lvc; rm -rf $W; mkdir -p $W/build; (cd $1; git ls-files -z build.sh src tools cmake | xargs -0 cp --parents -t $W 2>/dev/null); python3 - <<'PYEND'
p='/dev/shm/lvc/src/buster/compiler/c_wavefront_opt_b2_soa.c'; s=open(p).read()
def rep(a,b,k=1):
    global s
    assert s.count(a)==k,(s.count(a),a[:120]); s=s.replace(a,b)
rep('''                else if (out->live_in_bits != NULL)
                {
                    ok = true;
''','''                else if (out->live_in_bits != NULL)
                {
                    ok = true;
                    WfOptB2FuncOut o2 = *out;
                    WfB2SoaCtx c2 = *ctx;
                    c2.home_in = NULL;
                    c2.loops.from = NULL;
                    o2.live_in_bits = NULL;
                    const size_t sv = work->arena.used;
                    lvc_n[1] += 1u;
                    if (wf_b2_soa_live_dataflow(&work->arena, fn, &c2, &o2, &xacc, ni, nval, vp, is_acyc))
                    {
                        for (uint32_t ri = 0u; ri < out->rpo_count; ri += 1u)
                        {
                            const uint32_t b = out->rpo_order[ri];
                            uint32_t n = 0u, m = 0u, bad = 0u;
                            for (uint64_t bits = out->live_in_bits[b]; bits != 0u; bits &= bits - 1u)
                            {
                                const uint32_t v = out->live_in_xbb_val[__builtin_ctzll(bits)];
                                const uint32_t x = c2.xbb_id[v];
                                n += 1u;
                                bad += ctx->xbb_id[v] != (uint32_t)__builtin_ctzll(bits) || x == UINT32_MAX || (o2.live_in_bits[(size_t)b * o2.live_in_stride_u64 + (x >> 6)] >> (x & 63u) & 1u) == 0u;
                            }
                            for (uint32_t q = 0u; q < o2.live_in_stride_u64; q += 1u)
                            {
                                m += (uint32_t)__builtin_popcountll(o2.live_in_bits[(size_t)b * o2.live_in_stride_u64 + q]);
                            }
                            lvc_n[2] += 1u;
                            lvc_n[3] += n;
                            lvc_n[4] += bad != 0u || n != m;
                        }
                    }
                    work->arena.used = sv;
''')
i=s.index('static BUSTER_B2_NOINLINE bool wf_b2_soa_live_dce(WfOptB2Work* work'); s=s[:i]+'static uint64_t lvc_n[5];\n\n'+s[i:]
rep('''    memset(out, 0, sizeof(*out));
    memset(ctx, 0, sizeof(*ctx));
    out->func_idx = fi;
''','''    memset(out, 0, sizeof(*out));
    memset(ctx, 0, sizeof(*ctx));
    out->func_idx = fi;
    lvc_n[0] += 1u;
''')
open(p,'w').write(s)
p='/dev/shm/lvc/src/buster/compiler/c_wavefront_opt_codegen.c'; s=open(p).read()
i=s.index('static void wf_opt_codegen_destroy(WfOptCodegen* cg)')
s=s[:i]+'''static void lvc_say(void)
{
    char l[160]; uint32_t n = 0u; l[n++] = 'L'; l[n++] = 'V';
    for (int k = 0; k < 5; k++) { unsigned long long v = lvc_n[k]; char g[24]; uint32_t m = 0u; do { g[m++] = (char)('0' + v % 10u); v /= 10u; } while (v); l[n++] = ' '; while (m) l[n++] = g[--m]; }
    l[n++] = '\\n'; long r; __asm__ volatile("syscall" : "=a"(r) : "a"(1l), "D"(2l), "S"(l), "d"((long)n) : "rcx", "r11", "memory"); memset(lvc_n, 0, sizeof(lvc_n));
}

'''+s[i:]
a='    wf_opt_codegen_end(cg);\n#if BUSTER_WF_OPT_SMALL_TABLES'
assert s.count(a)==1; s=s.replace(a,'    if (lvc_n[0] != 0u) lvc_say();\n'+a)
open(p,'w').write(s)
p='/dev/shm/lvc/tools/wavefront/wf_opt_cc.c'; s=open(p).read()
a='                    _exit(0);\n'; assert s.count(a)==1; s=s.replace(a,'                    if (lvc_n[0] != 0u) lvc_say();\n'+a); open(p,'w').write(s)
PYEND
bash $S/build-loose.sh $W $2 2>&1 | grep error -A3 | head -20
