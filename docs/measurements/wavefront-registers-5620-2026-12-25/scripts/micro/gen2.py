# gen2.py: as gen.py, for a store and a load whose distance changes from turn to turn.
# Each turn has K stores and one more. The one more stands between the pair or behind it, by a bit of a pattern that the branch predictor learns.
#   fixed: always between; behind: always behind; alt: every other turn; rnd: by 64 random bits, repeated; dep: like rnd, and the load's result decides nothing else
#   far: like rnd, but the pair is fixed and the stores vary in front of it (a control: the same branches and stores, a fixed distance)
import random
KS=list(range(0,19)); MODES=['fixed','behind','alt','rnd','far']; T=1<<20
o=['.text']
def stores(k,b=0): return ['mov %%r9,%d(%%rsi)'%(8*((b+i)%16)) for i in range(k)]
random.seed(5); rnd=random.getrandbits(64)
pat={'fixed':(1<<64)-1,'behind':0,'alt':0x5555555555555555,'rnd':rnd,'far':rnd}
for m in MODES:
    for k in KS:
        f='f_%s_%d'%(m,k); o+=['.p2align 6','.globl '+f,f+':','push %rbx','mov %rdi,%rbx','mov $%d,%%r8d'%T,'movabs $%d,%%r10'%pat[m],'xor %eax,%eax','jmp 1f','.p2align 6','1:']
        if m!='far':
            o+=['mov %rax,0x10(%rbx)']+stores(k)+['ror $1,%r10','jnc 2f']+stores(1,20)+['mov 0x10(%rbx),%rax','add $1,%rax','jmp 3f','2:','mov 0x10(%rbx),%rax','add $1,%rax']+stores(1,20)+['3:']
        else:
            o+=['ror $1,%r10','jnc 2f']+stores(1,20)+['mov %rax,0x10(%rbx)']+stores(k)+['mov 0x10(%rbx),%rax','add $1,%rax','jmp 3f','2:','mov %rax,0x10(%rbx)']+stores(k)+['mov 0x10(%rbx),%rax','add $1,%rax']+stores(1,20)+['3:']
        o+=['dec %r8d','jnz 1b','pop %rbx','ret']
o+=['.section .note.GNU-stack,"",@progbits']
open('loops2.s','w').write('\n'.join(o)+'\n')
s=open('main.c').read(); import re
s=re.sub(r'typedef void Fn\(void\*, void\*\);\n.*?\nstatic struct .*?\n','typedef void Fn(void*, void*);\n%s\nstatic struct { const char* mode; int k; Fn* f; } T[] = { %s };\n'%('\n'.join('Fn f_%s_%d;'%(m,k) for m in MODES for k in KS),', '.join('{"%s", %d, f_%s_%d}'%(m,k,m,k) for m in MODES for k in KS)),s,flags=re.S)
s=re.sub(r'/ \d+\.0;','/ %d.0;'%T,s); s=s.replace('A, B + 1024','A, B + 1024')
open('main2.c','w').write(s)
