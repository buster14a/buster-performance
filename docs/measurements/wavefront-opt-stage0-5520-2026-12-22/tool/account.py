#!/usr/bin/env python3
# account.py: every executed instruction in one class, ours against LLVM's SROA + back end; columns add up to the totals.
import re,sys,subprocess,collections
import os; S=os.environ['WORK']
def load(cg):
    cnt=collections.Counter(); addr=0; skip=False
    sub=lambda t,b: b if t=='*' else b+int(t[1:],0) if t[0]=='+' else b-int(t[1:],0) if t[0]=='-' else int(t,0)
    for l in open(cg):
        if not l.strip(): continue
        c=l[0]
        if c.isdigit() or c in '+-*':
            p=l.split(); addr=sub(p[0],addr)
            if skip: skip=False; continue
            cnt[addr]+=int(p[2]) if len(p)>2 else int(p[1])
        elif l.startswith('calls='): skip=True
    return cnt
D={}
def dis(b):
    if b not in D:
        r=[]
        for l in subprocess.run(['objdump','-d','--no-show-raw-insn','-M','intel',b],capture_output=True,text=True).stdout.splitlines():
            m=re.match(r'\s*([0-9a-f]+):\t(?:rex(?:\.\w+)? )?(\S+)\s*(.*)',l)
            if m: r.append((int(m.group(1),16),m.group(2),re.sub(r'\s*[<#].*','',m.group(3)).strip()))
        D[b]=r
    return D[b]
ORDER=['stack loads and stores','register copies','lea','constants into registers','sign and zero extensions','compares, tests, setcc','arithmetic','other loads and stores','jumps','calls, returns, push, pop','other']
def kind(op,a):
    if op in('lock','rep','repz','repnz','notrack','bnd','data16') and a:
        q=a.split(None,1); op=q[0]; a=q[1] if len(q)>1 else ''
    mem='[' in a; stack=bool(re.search(r'\[(rbp|rsp)[^\]]*\]',a)); ops=a.split(',')
    if op.startswith('nop') or op in('endbr64','cs'): return 'other'
    if op in('push','pop','leave','call','ret'): return 'calls, returns, push, pop'
    if op[0]=='j': return 'jumps'
    if op.startswith('set') or op in('cmp','test','bt','ucomisd','comisd','ucomiss','comiss'): return 'compares, tests, setcc'
    if op=='lea': return 'lea'
    if op in('movzx','movsx','movsxd','cdqe','cdq','cqo'): return 'sign and zero extensions'
    if op in('mov','movabs','movss','movsd','movaps','movups','movdqa','movdqu','movq','movd'):
        if mem: return 'stack loads and stores' if stack else 'other loads and stores'
        s=ops[1].strip() if len(ops)>1 else ''
        return 'constants into registers' if re.match(r'^-?0x|^-?\d',s) else 'register copies'
    if mem: return 'other loads and stores'
    return 'arithmetic'
def run(b,cg):
    cnt=load(cg); T=collections.Counter(); C=collections.Counter(); ins=dis(b); seen=0
    for i,(a,op,ar) in enumerate(ins):
        n=cnt.get(a,0)
        if not n: continue
        seen+=n; T[kind(op,ar)]+=n
        nx=ins[i+1] if i+1<len(ins) else (0,'',''); pv=ins[i-1] if i else (0,'','')
        if op=='lea' and re.search(r'\[rip',ar) and nx[1]=='mov' and re.match(r'QWORD PTR \[rbp-0x[0-9a-f]+\],'+ar.split(',')[0]+'$',nx[2]): C['A label table']+=n
        elif op=='mov' and re.match(r'QWORD PTR \[rbp',ar) and pv[1]=='lea' and '[rip' in pv[2]: C['A label table']+=n
        elif op.startswith('movs') and 'xmm' in ar and re.search(r'\[rbp',ar): C['B or real FP spills']+=n
        elif (op=='push' and ar=='rbp') or (op=='mov' and ar=='rbp,rsp') or op=='leave' or (op=='sub' and ar.startswith('rsp,')): C['C frame set-up']+=n
    T['other']+=sum(cnt.values())-seen
    return sum(cnt.values()),T,C
P=[('speedtest1','st25','st.0'),('arithmetic','arithmetic','luafix'),('calls','calls','luafix'),('closures','closures','luafix'),('strings','strings','luafix'),('tables','tables','luafix')]
X=sys.argv[1] if len(sys.argv)>1 else 'opt'; Y=sys.argv[2] if len(sys.argv)>2 else 'be'
R=[]
for name,f,bin_ in P:
    o=run(f'{S}/exe/{X}.{bin_}',f'{S}/cg/{X}.{f}.out'); l=run(f'{S}/exe/{Y}.{bin_}',f'{S}/cg/{Y}.{f}.out'); R.append((name,o,l))
print('%-28s'%f'M instructions, {X} - {Y}',*('%11s'%r[0] for r in R))
print('%-28s'%X,*('%11.1f'%(r[1][0]/1e6) for r in R)); print('%-28s'%Y,*('%11.1f'%(r[2][0]/1e6) for r in R))
print('%-28s'%'ratio',*('%11.3f'%(r[1][0]/r[2][0]) for r in R)); print('%-28s'%'excess',*('%+11.1f'%((r[1][0]-r[2][0])/1e6) for r in R))
for k in ORDER: print('%-28s'%('  '+k),*('%+11.1f'%((r[1][1][k]-r[2][1][k])/1e6) for r in R))
print('%-28s'%'  sum',*('%+11.1f'%(sum(r[1][1][k]-r[2][1][k] for k in ORDER)/1e6) for r in R))
print('%-28s'%'cut needed for 1.10x',*('%11.1f'%((r[1][0]-1.1*r[2][0])/1e6) for r in R)); print('%-28s'%'cut needed for 1.25x',*('%11.1f'%((r[1][0]-1.25*r[2][0])/1e6) for r in R))
print('of ours, by cause:')
for k in ('A label table','B or real FP spills','C frame set-up'): print('%-28s'%('  '+k),*('%11.1f'%(r[1][2][k]/1e6) for r in R))
