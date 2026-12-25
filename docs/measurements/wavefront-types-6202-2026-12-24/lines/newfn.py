# newfn.py CORPUS: of the functions that only `both` has: lines a unit, bytes that ran at all, calls
import subprocess,sys,re,bisect,collections
S='/tmp/claude-0/s/828884553907/scratchpad/'; u=sys.argv[1]
def syms(d):
    F=[]
    for l in subprocess.run(['nm','-S','--defined-only',d],capture_output=True,text=True).stdout.splitlines():
        p=l.split()
        if len(p)==4 and p[2] in 'tT': F.append((int(p[0],16),int(p[1],16),re.sub(r'\.\d+$','',p[3])))
    F.sort(); return F
O={f[2] for f in syms(S+'nc0/buster-wf-cc')}; F=syms(S+'nc1/buster-wf-cc'); A=[f[0] for f in F]
L={}
for l in open(f'{S}step/u-both-{u}.txt.lines'): a,n=l.split(); L[int(a,16)]=int(n)
N=max(L.values()); R=collections.defaultdict(dict)
for l in open(f'{S}step/u-both-{u}.txt'):
    a,n=l.split()[:2]; a=int(a,16); i=bisect.bisect_right(A,a)-1; R[i][a]=int(n)
# instruction lengths: distance to the next instruction in the disassembly
D={}; prev=None
for l in subprocess.run(['objdump','-d','--no-show-raw-insn','-j','.text',S+'nc1/buster-wf-cc'],capture_output=True,text=True).stdout.splitlines():
    m=re.match(r'\s+([0-9a-f]+):\t',l)
    if m:
        a=int(m.group(1),16)
        if prev is not None: D[prev]=a-prev
        prev=a
t=0; tb=0; rows=[]
for i,r in R.items():
    if F[i][2] in O: continue
    ls={a>>6 for a in r}; per=sum(L[k] for k in ls)/N; by=sum(D.get(a,4) for a in r); rows.append((per,F[i][2],F[i][1],by,r.get(F[i][0],0),len(ls),hex(F[i][0]))); t+=per; tb+=by
rows.sort(reverse=True); print(u,'new functions run',len(rows),'lines a unit %.1f'%t,'bytes run',tb)
for x in rows[:40]: print('%5.2f lines/unit %-34s size %4d, ran %4d bytes, calls %5d, lines %d at %s'%x)
