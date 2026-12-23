# gen.py OUT.S: the kernels of the second question, for each width and arm. The scalar instructions are the two-address ones that
# buster-wf-opt emits. An arm changes how they are encoded or where the wide work is, and nothing else:
#   sse  wide work in registers 0 to 15, scalar work in SSE forms
#   vex  the same registers, scalar work in VEX forms
#   vz   as sse, with vzeroupper between the wide work and the scalar work
#   up   as sse, with the wide work in registers 16 to 31
# Every function begins with clean upper halves, and clears them before it returns if it wrote registers 0 to 15.
import re,sys
out=['# Made by gen.py.','\t.text']
def vex(l): # OP a, b is VOP a, b, b; a move from or to memory, and between registers, keeps two operands
    op,_,args=l.strip().partition(' ')
    if op in('movss','movsd','movaps','ucomisd'): return 'v%s %s'%(op,args)
    if op in('addss','mulss','addsd','mulsd'): return 'v%s %s, %s'%(op,args,args.rsplit(', ',1)[1])
    return l
def kernel(name,bits,arm,body):
    base=16 if arm=='up' else 0; reg='zmm' if bits==512 else 'ymm'; lines=[]
    for l in body.strip('\n').split('\n'):
        l=l.strip()
        if l=='CLEAR': l='vzeroupper' if arm=='vz' else ''
        if l.startswith('VZ '): l=l[3:] if arm=='vz' else ''
        l=re.sub(r'\bV(\d)\b',lambda m:'%%%s%d'%(reg,base+int(m.group(1))),l)
        l=re.sub(r'\bH(\d)\b',lambda m:'%%ymm%d'%(base+int(m.group(1))),l); l=re.sub(r'\bL(\d)\b',lambda m:'%%xmm%d'%(base+int(m.group(1))),l)
        l=re.sub(r'\bS(\d)\b',r'%xmm\1',l).replace('BYTES',str(bits//8)).replace('F32',str(bits//32)).replace('F64',str(bits//64))
        if arm=='vex': l=vex(l)
        if l: lines.append(l if l.endswith(':') else '\t'+l)
    f='%s_%d_%s'%(name,bits,arm)
    out.extend(['\t.p2align 4','\t.globl %s'%f,'\t.type %s, @function'%f,f+':']+lines+(['\tvzeroupper'] if arm!='up' else [])+['\tret','\t.size %s, .-%s'%(f,f)])
# rdi output, rsi and r9 inputs, rdx elements, rcx constants, r8 where a sum goes
AXPY='''
vbroadcastss (%rcx), V3
xorl %eax, %eax
leaq -F32(%rdx), %r10
1:
vmovups (%rsi,%rax,4), V0
vmulps V3, V0, V0
vaddps (%rdi,%rax,4), V0, V0
vmovups V0, (%rdi,%rax,4)
addq $F32, %rax
cmpq %r10, %rax
jbe 1b
CLEAR
cmpq %rdx, %rax
jae 3f
movss (%rcx), S3
2:
movss (%rsi,%rax,4), S0
mulss S3, S0
addss (%rdi,%rax,4), S0
movss S0, (%rdi,%rax,4)
incq %rax
cmpq %rdx, %rax
jb 2b
3:
'''
def dot(bits,arm):
    halve='vextractf64x4 $1, V0, H1\nvaddps H1, H0, H0\n' if bits==512 else ''
    low='vextractf32x4 $1, H0, S1\nvaddps S1, L0, S0\n' if arm=='up' else 'vextractf128 $1, H0, S1\nvaddps S1, S0, S0\n'
    return '''
vpxord V0, V0, V0
xorl %eax, %eax
leaq -F32(%rdx), %r10
1:
vmovups (%rsi,%rax,4), V1
vmulps (%r9,%rax,4), V1, V1
vaddps V1, V0, V0
addq $F32, %rax
cmpq %r10, %rax
jbe 1b
'''.replace('vpxord V0, V0, V0','vpxord V0, V0, V0' if bits==512 or arm=='up' else 'vpxor V0, V0, V0')+halve+low+'''vmovhlps S0, S0, S1
vaddps S1, S0, S0
vmovshdup S0, S1
vaddss S1, S0, S0
CLEAR
cmpq %rdx, %rax
jae 3f
2:
movss (%rsi,%rax,4), S1
mulss (%r9,%rax,4), S1
addss S1, S0
incq %rax
cmpq %rdx, %rax
jb 2b
3:
movss S0, (%r8)
'''
POLY='''
vbroadcastsd (%rcx), V4
vbroadcastsd 8(%rcx), V5
vbroadcastsd 16(%rcx), V6
vbroadcastsd 24(%rcx), V7
xorl %eax, %eax
leaq -F64(%rdx), %r10
1:
vmovupd (%rsi,%rax,8), V0
vmulpd V7, V0, V1
vaddpd V6, V1, V1
vmulpd V0, V1, V1
vaddpd V5, V1, V1
vmulpd V0, V1, V1
vaddpd V4, V1, V1
vmovupd V1, (%rdi,%rax,8)
addq $F64, %rax
cmpq %r10, %rax
jbe 1b
CLEAR
cmpq %rdx, %rax
jae 3f
movsd (%rcx), S4
movsd 8(%rcx), S5
movsd 16(%rcx), S6
movsd 24(%rcx), S7
2:
movsd (%rsi,%rax,8), S0
movaps S7, S1
mulsd S0, S1
addsd S6, S1
mulsd S0, S1
addsd S5, S1
mulsd S0, S1
addsd S4, S1
movsd S1, (%rdi,%rax,8)
incq %rax
cmpq %rdx, %rax
jb 2b
3:
'''
# Each turn: two wide multiplications and stores, then a product that is stored and one that is summed.
MIX='''
vbroadcastss 32(%rcx), V3
movsd 8(%rcx), S5
movsd 16(%rcx), S6
xorl %eax, %eax
xorl %r10d, %r10d
1:
VZ vbroadcastss 32(%rcx), V3
vmovups (%rsi,%r10), V0
vmovups BYTES(%rsi,%r10), V1
vmulps V3, V0, V0
vmulps V3, V1, V1
vmovups V0, (%rdi,%r10)
vmovups V1, BYTES(%rdi,%r10)
CLEAR
movsd (%r9,%rax,8), S0
mulsd S5, S0
movsd 8(%r9,%rax,8), S1
mulsd S5, S1
addsd S1, S6
movsd S0, 4096(%rdi,%rax,8)
leaq 2*BYTES(%r10), %r10
andl $2047, %r10d
incq %rax
cmpq %rdx, %rax
jb 1b
movsd S6, (%r8)
'''
for bits in(512,256):
    for arm in('sse','vex','vz','up'):
        kernel('axpy',bits,arm,AXPY); kernel('dot',bits,arm,dot(bits,arm)); kernel('poly',bits,arm,POLY); kernel('mix',bits,arm,MIX)
out.append('\t.section .note.GNU-stack,"",@progbits'); open(sys.argv[1],'w').write('\n'.join(out)+'\n')
