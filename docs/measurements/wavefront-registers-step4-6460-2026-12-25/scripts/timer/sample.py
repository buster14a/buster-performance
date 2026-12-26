# sample.py TREE OUT: B2's kernels over a dump, sampled by a timer signal every 251 us
import sys,subprocess
T,O=sys.argv[1:3]; subprocess.run('rm -rf %s; mkdir -p %s/build; cd %s; tar cf - src tools build.sh cmake | tar xf - -C %s'%(O,O,T,O),shell=True,check=True)
t=O+'/tools/wavefront/wf_opt_b2_test.c'; q=open(t).read(); k=q.rindex('\nint main('); q='#define _GNU_SOURCE\n#include <signal.h>\n#include <time.h>\n#include <ucontext.h>\n#include <sys/syscall.h>\n#include <unistd.h>\n'+q[:k]+'\nint old_main('+q[k+len('\nint main('):]
q+='''
static uint64_t sp_at[1u << 24]; static volatile uint32_t sp_n;
static void sp_hit(int s, siginfo_t* i, void* u) { (void)s; (void)i; if (sp_n < (1u << 24)) sp_at[sp_n++] = (uint64_t)((ucontext_t*)u)->uc_mcontext.gregs[REG_RIP]; }
int main(int argc, char** argv)
{
    WfOptModule mod; WfOptSoAModule smod; memset(&mod, 0, sizeof(mod)); memset(&smod, 0, sizeof(smod)); char why[160] = "";
    FILE* f = fopen(argv[1], "rb"); fseek(f, 0, SEEK_END); const size_t n = (size_t)ftell(f); rewind(f); uint8_t* buf = (uint8_t*)malloc(n + 64u); if (fread(buf, 1, n, f) != n) return 1; fclose(f);
    if (!wf_opt_mod_init_ex(&mod, 512u * 1024u * 1024u, 65536u, 16384u, 131072u, 4u * 1024u * 1024u, 32u * 1024u * 1024u, 131072u) || !wf_opt_load_bin(buf, n, &mod, why, sizeof(why)) || !wf_b2_soa_build_from_mod(&mod, &smod, 512u * 1024u * 1024u)) { puts(why); return 1; }
    WfOptB2Work work; memset(&work, 0, sizeof(work)); if (!wf_b2_work_init(&work, 512u * 1024u * 1024u)) return 1; work.syms = mod.syms;
    struct sigaction sa; memset(&sa, 0, sizeof(sa)); sa.sa_sigaction = sp_hit; sa.sa_flags = SA_SIGINFO | SA_RESTART; sigaction(SIGUSR1, &sa, NULL);
    struct sigevent ev; memset(&ev, 0, sizeof(ev)); ev.sigev_notify = SIGEV_THREAD_ID; ev.sigev_signo = SIGUSR1; ev._sigev_un._tid = (pid_t)syscall(SYS_gettid); timer_t tm; if (timer_create(CLOCK_MONOTONIC, &ev, &tm)) return 2;
    const int rounds = atoi(argv[2]); struct itimerspec it = { { 0, 251000 }, { 0, 251000 } }; struct timespec a, b;
    timer_settime(tm, 0, &it, NULL); clock_gettime(CLOCK_MONOTONIC, &a);
    for (int r = 0; r < rounds; r += 1) for (uint32_t fi = 0u; fi < mod.func_count; fi += 1u) { WfOptB2FuncOut out; memset(&out, 0, sizeof(out)); (void)wf_b2_soa_run_func(&work, &smod.funcs[fi], fi, WF_B2_K_ALL, false, &out); }
    clock_gettime(CLOCK_MONOTONIC, &b); memset(&it, 0, sizeof(it)); timer_settime(tm, 0, &it, NULL);
    FILE* o = fopen(argv[3], "w"); fprintf(o, "# %f ms a round, %u samples\\n", ((double)(b.tv_sec - a.tv_sec) * 1e3 + (double)(b.tv_nsec - a.tv_nsec) / 1e6) / rounds, sp_n); for (uint32_t k = 0u; k < sp_n; k += 1u) fprintf(o, "%llx\\n", (unsigned long long)sp_at[k]); fclose(o);
    return 0;
}
'''
open(t,'w').write(q)
