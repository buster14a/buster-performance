#!/bin/bash
# drv.sh NAME TREE [DRIVER-SOURCE PROGRAM]: a driver of TREE that samples itself every 251 us of its run, into /dev/shm/drv-NAME/build/drv
S=/tmp/claude-0/s/038137940478/scratchpad/step4; O=/dev/shm/drv-$1; rm -rf $O; mkdir -p $O/build; (cd $2; git ls-files -z build.sh src tools cmake | xargs -0 cp --parents -t $O 2>/dev/null); python3 - $O <<'P'
import sys
O=sys.argv[1]; p=O+'/src/buster/compiler/c_wavefront_sys.h'; s=open(p).read()
def rep(a,b,k=1):
    global s
    assert s.count(a)==k,(s.count(a),a[:90]); s=s.replace(a,b)
rep('''__attribute__((noreturn)) static inline void wf_sys_exit(int code)
{
''','''static inline long sp_sys(long n, long a, long b, long c, long d) { long r; register long r10 __asm__("r10") = d; __asm__ volatile("syscall" : "=a"(r) : "a"(n), "D"(a), "S"(b), "d"(c), "r"(r10) : "rcx", "r11", "memory"); return r; }
extern uint64_t sp_at[1u << 17]; extern volatile uint32_t sp_n; extern int sp_timer;
static inline void sp_off(void)
{
    if (sp_timer >= 0)
    {
        sp_sys(226, sp_timer, 0, 0, 0); // timer_delete
        const long fd = sp_sys(2, (long)"/dev/shm/drv.samples", 02001 | 0100, 0644, 0);
        sp_sys(1, fd, (long)sp_at, (long)sp_n * 8, 0);
        const long in = sp_sys(2, (long)"/proc/self/smaps", 0, 0, 0); const long to = sp_sys(2, (long)"/dev/shm/drv.smaps", 01001 | 0100, 0644, 0);
        static char sp_text[1u << 16]; for (long got; (got = sp_sys(0, in, (long)sp_text, sizeof(sp_text), 0)) > 0;) sp_sys(1, to, (long)sp_text, got, 0);
        sp_sys(62, sp_sys(39, 0, 0, 0, 0), 19, 0, 0);
        sp_timer = -1;
    }
}
__attribute__((noreturn)) static inline void wf_sys_exit(int code)
{
    sp_off();
''')
open(p,'w').write(s)
p=O+'/tools/wavefront/wf_cc_start.c'; s=open(p).read()
rep('static int wf_cc_main(int argc, char** argv);\n','''static int wf_cc_main(int argc, char** argv);
uint64_t sp_at[1u << 17]; volatile uint32_t sp_n; int sp_timer = -1;
__attribute__((naked)) static void sp_back(void) { __asm__("movl $15, %eax\\n\\tsyscall"); }
__attribute__((no_stack_protector)) static void sp_hit(int s, void* i, void* u) { (void)s; (void)i; if (sp_n < (1u << 17) - 2u) { sp_at[sp_n] = *(const uint64_t*)((const char*)u + 40 + 16 * 8); sp_at[sp_n + 1u] = **(const uint64_t* const*)((const char*)u + 40 + 15 * 8); sp_n = sp_n + 2u; } }
static void sp_on(void)
{
    struct { void* h; unsigned long f; void* r; unsigned long m; } sa = { (void*)sp_hit, 0x14000004ul, (void*)sp_back, 0 };
    struct { long v; int sig, notify, tid; int pad[11]; } ev; memset(&ev, 0, sizeof(ev)); ev.sig = 10; ev.notify = 4; ev.tid = (int)sp_sys(186, 0, 0, 0, 0);
    sp_sys(13, 10, (long)&sa, 0, 8); if (sp_sys(222, 1, (long)&ev, (long)&sp_timer, 0) == 0) { long it[4] = { 0, 251000, 0, 251000 }; sp_sys(223, sp_timer, 0, (long)it, 0); }
}
''')
rep('    const int code = wf_cc_main((int)entry_sp[0], (char**)(entry_sp + 1));\n','    sp_on();\n    const int code = wf_cc_main((int)entry_sp[0], (char**)(entry_sp + 1));\n')
open(p,'w').write(s)
P
sed 's/-Werror//g; s/ -c / -g -c /' $S/../step1/build-opt.sh > $S/rt/bo.sh; bash $S/rt/bo.sh $O $O/build/drv 2>&1 | grep -E "error" -A4 | head
