# make.py TREE OUT: a copy of TREE's K-RA with a clock around its parts, and a main that times every function of a dump
import sys,os,re,subprocess
T,O=sys.argv[1:3]; subprocess.run('rm -rf %s; mkdir -p %s/build; cd %s; tar cf - src tools build.sh cmake | tar xf - -C %s'%(O,O,T,O),shell=True,check=True)
p=O+'/src/buster/compiler/c_wavefront_opt_b2_soa.c'; s=open(p).read()
names={1:'wf_b2_soa_live_dce',2:'wf_b2_soa_match',3:'wf_b2_soa_ra',4:'wf_b2_soa_ra_build_intervals',5:'wf_b2_soa_ra_alloc',6:'wf_b2_soa_ra_exact_hazards',7:'wf_b2_soa_ra_over_calls',8:'wf_b2_soa_ra_price_slots',9:'wf_b2_soa_ra_price_every_slot',10:'wf_b2_soa_over_call',11:'wf_b2_soa_ra_list_moves',12:'wf_b2_soa_ra_emit_fast',13:'wf_b2_soa_ra_finish_spills',14:'wf_b2_soa_live_dataflow',15:'wf_b2_soa_dce_homes_le64',16:'wf_b2_soa_dce_homes_fixpoint',17:'wf_b2_soa_ra_merge_homes',18:'wf_b2_soa_ra_scan_mops',19:'wf_b2_soa_ra_scan_hazards',20:'wf_b2_soa_resolve_all_edges',21:'wf_b2_soa_walk_slot',22:'wf_b2_soa_ra_ext_livein_wide',23:'wf_b2_soa_ra_pack_spilled_locs',24:'wf_b2_soa_color_spills',25:'wf_b2_soa_emit_nonfast',26:'wf_b2_soa_emit_slow',27:'wf_b2_soa_emit_sync_rmask',28:'wf_b2_soa_compute_bb_rmask',29:'wf_b2_soa_emit_reload',30:'wf_b2_soa_emit_home_movs',31:'wf_b2_soa_place_moves'}
have=[]
for i,n in names.items():
    d=re.search(r'\nstatic [^;{}=]*?\b'+n+r'\(',s)
    if not d: continue
    have.append((i,n)); head=s[:d.end()]; rest=s[d.end():]
    # calls behind the definition: NAME(...) -> TK(i, NAME(...)) by a macro, which doesn't expand itself again
    e=rest.index('\n}\n')+3
    void=re.match(r'\nstatic (?:BUSTER_\w+ |inline |__attribute__\(\([a-z_]+\)\) )*void ',d.group(0)) is not None
    mac='#define %s(...) %s(%d, %s(__VA_ARGS__))\n'%(n,'TKV' if void else 'TK',i,n)
    s=head+rest[:e]+mac+rest[e:]
s='''#include <x86intrin.h>
#include <stdint.h>
static uint64_t tk_cyc[32], tk_num[32];
#define TK(i, x) ({ unsigned tk_a; const uint64_t tk_s = __rdtscp(&tk_a); __auto_type tk_r = (x); tk_cyc[i] += __rdtscp(&tk_a) - tk_s; tk_num[i] += 1u; tk_r; })
#define TKV(i, x) do { unsigned tk_a; const uint64_t tk_s = __rdtscp(&tk_a); (x); tk_cyc[i] += __rdtscp(&tk_a) - tk_s; tk_num[i] += 1u; } while (0)
'''+s
open(p,'w').write(s); open(O+'/names.txt','w').write('\n'.join('%d %s'%x for x in have))
t=O+'/tools/wavefront/wf_opt_b2_test.c'; q=open(t).read(); k=q.rindex('\nint main('); q=q[:k]+'\nint old_main('+q[k+len('\nint main('):]
q+='''
int main(int argc, char** argv)
{
    static const char* const names[32] = { '''+', '.join('[%d] = "%s"'%(i,n.replace('wf_b2_soa_','')) for i,n in have)+''' };
    WfOptModule mod; WfOptSoAModule smod; memset(&mod, 0, sizeof(mod)); memset(&smod, 0, sizeof(smod)); char why[160] = "";
    FILE* f = fopen(argv[1], "rb"); fseek(f, 0, SEEK_END); const size_t n = (size_t)ftell(f); rewind(f); uint8_t* buf = (uint8_t*)malloc(n + 64u); if (fread(buf, 1, n, f) != n) return 1; fclose(f);
    if (!wf_opt_mod_init_ex(&mod, 512u * 1024u * 1024u, 65536u, 16384u, 131072u, 4u * 1024u * 1024u, 32u * 1024u * 1024u, 131072u) || !wf_opt_load_bin(buf, n, &mod, why, sizeof(why)) || !wf_b2_soa_build_from_mod(&mod, &smod, 512u * 1024u * 1024u)) { puts(why); return 1; }
    WfOptB2Work work; memset(&work, 0, sizeof(work)); if (!wf_b2_work_init(&work, 512u * 1024u * 1024u)) return 1; work.syms = mod.syms;
    const int rounds = argc > 2 ? atoi(argv[2]) : 20;
    uint64_t (*best)[32] = calloc(mod.func_count, sizeof(*best)); uint64_t num[32] = { 0 }; memset(best, 0xFF, mod.func_count * sizeof(*best));
    for (int r = 0; r < rounds; r += 1) for (uint32_t fi = 0u; fi < mod.func_count; fi += 1u)
    {
        WfOptB2FuncOut out; memset(&out, 0, sizeof(out)); memset(tk_cyc, 0, sizeof(tk_cyc)); memset(tk_num, 0, sizeof(tk_num));
        (void)wf_b2_soa_run_func(&work, &smod.funcs[fi], fi, WF_B2_K_ALL, false, &out);
        for (int i = 0; i < 32; i += 1) { if (tk_cyc[i] < best[fi][i]) best[fi][i] = tk_cyc[i]; if (r == 0) num[i] += tk_num[i]; }
    }
    for (int i = 0; i < 32; i += 1) if (names[i]) { uint64_t t = 0; for (uint32_t fi = 0u; fi < mod.func_count; fi += 1u) t += best[fi][i]; printf("%s %llu %llu\\n", names[i], (unsigned long long)t, (unsigned long long)num[i]); }
    return 0;
}
'''
open(t,'w').write(q)
