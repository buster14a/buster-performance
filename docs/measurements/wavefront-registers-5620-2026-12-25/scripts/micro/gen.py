# gen.py: loops in which a value goes through memory once a turn, with K other stores between its store and its load.
# Each prints user cycles a turn. The chain is store -> load -> add 1 -> store, so a turn takes the forwarding's latency and one more.
# modes: same: the load names the same base register; copy: a copy of it by mov; other: a register that holds the same address but was loaded from memory;
#        call: the K stores and the load are in a called function, whose base register is a copy; frame: like call, with rbp and rsp set up as wavefront code does.
import sys
KS=list(range(0,17))+[20,24,32]; MODES=['same','copy','other','late','call','frame']; T=2000000
o=['.text']
def stores(k): return ['mov %%r9,%d(%%rsi)'%(8*(i%16)) for i in range(k)]
for m in MODES:
    for k in KS:
        f='f_%s_%d'%(m,k); o+=['.p2align 6','.globl '+f,f+':','push %rbx','push %r12','push %r13','push %r14','push %rbp','mov %rdi,%rbx','mov %rbx,%rcx','mov %rdi,0x40(%rdi)','mov 0x40(%rdi),%rdx','mov $%d,%%r8d'%T,'xor %eax,%eax','jmp 1f','.p2align 6','1:']
        if m in('same','copy','other'):
            b={'same':'rbx','copy':'rcx','other':'rdx'}[m]
            o+=['mov %rax,0x10(%rbx)']+stores(k)+['mov 0x10(%%%s),%%rax'%b,'add $1,%rax']
        elif m=='late': # the store's address comes from memory in each turn, as in a function that keeps a pointer in a slot
            o+=['mov 0x40(%rbx),%r10','mov %rax,0x10(%r10)']+stores(k)+['mov 0x10(%rbx),%rax','add $1,%rax']
        elif m=='call': o+=['mov %rax,0x10(%rbx)','mov %rbx,%rdi','call g_%s_%d'%(m,k),'add $1,%rax']
        else: o+=['mov %rax,0x10(%rbx)','mov %rbx,%rdi','call g_%s_%d'%(m,k),'add $1,%rax']
        o+=['dec %r8d','jnz 1b','pop %rbp','pop %r14','pop %r13','pop %r12','pop %rbx','ret']
        if m=='call': o+=['.p2align 5','g_call_%d:'%k]+stores(k)+['mov 0x10(%rdi),%rax','ret']
        if m=='frame': o+=['.p2align 5','g_frame_%d:'%k,'push %rbp','mov %rsp,%rbp','push %rbx','sub $0xb8,%rsp']+['mov %%r9,-%d(%%rbp)'%(16+8*(i%16)) for i in range(k)]+['mov %rdi,%rbx','mov 0x10(%rbx),%rax','mov -8(%rbp),%rbx','leave','ret']
o+=['.section .note.GNU-stack,"",@progbits']
open('loops.s','w').write('\n'.join(o)+'\n')
c='''#define _GNU_SOURCE
#include <linux/perf_event.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/syscall.h>
#include <unistd.h>
typedef void Fn(void*, void*);
%s
static struct { const char* mode; int k; Fn* f; } T[] = { %s };
static _Alignas(4096) char A[4096], B[8192];
static uint64_t now(int fd) { uint64_t x = 0; if (fd < 0) { x = __builtin_ia32_rdtsc(); } else { (void)!read(fd, &x, 8); } return x; }
int main(void)
{
    struct perf_event_attr a; memset(&a, 0, sizeof a); a.size = sizeof a; a.type = PERF_TYPE_HARDWARE; a.config = PERF_COUNT_HW_CPU_CYCLES; a.exclude_kernel = 1; a.exclude_hv = 1;
    const int fd = (int)syscall(SYS_perf_event_open, &a, 0, -1, -1, 0);
    if (fd < 0) { printf("no cycle counter here: time stamps\\n"); }
    for (unsigned i = 0; i < sizeof T / sizeof T[0]; i++)
    {
        double best = 1e30;
        for (int r = 0; r < 3; r++) { uint64_t x, y; x = now(fd); T[i].f(A, B + 1024); y = now(fd); const double c = (double)(y - x) / %d.0; best = c < best ? c : best; }
        if (i == 0 || strcmp(T[i].mode, T[i - 1].mode) != 0) printf("\\n%%-6s", T[i].mode);
        printf(" %%d:%%.1f", T[i].k, best);
    }
    printf("\\n"); return 0;
}
'''%('\n'.join('Fn f_%s_%d;'%(m,k) for m in MODES for k in KS),', '.join('{"%s", %d, f_%s_%d}'%(m,k,m,k) for m in MODES for k in KS),T)
open('main.c','w').write(c)
