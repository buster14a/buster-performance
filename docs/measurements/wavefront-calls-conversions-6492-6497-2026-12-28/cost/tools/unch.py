# unch.py DIR FILE RUNS BASE ARMS...: cycles of functions whose code (size and bytes but for displacements) is the same in both, and of the others
import sys,re,subprocess,bisect,collections
D,F,R,base=sys.argv[1:5]; arms=sys.argv[5:]
t=collections.defaultdict(collections.Counter)
for l in open(F):
    c,ip,n=l.split()
    if re.search(r'-p\d+$',c): t[c][int(ip,16)]+=int(n)
K=200.003/int(R); ps=sorted({int(c.rsplit('-p',1)[1]) for c in t})
def syms(x):
    s=[]
    for l in subprocess.run(['nm','-n','-S',f'{D}/{x}'],capture_output=True,text=True).stdout.split('\n'):
        f=l.split()
        if len(f)==4 and f[2] in 'tTwW': s.append((int(f[0],16),int(f[1],16),f[3].split('.')[0]))
    return s
def code(x,s):
    out=subprocess.run(['objdump','-d','--no-show-raw-insn',f'{D}/{x}'],capture_output=True,text=True).stdout
    d={};cur=None
    for l in out.split('\n'):
        m=re.match(r'^[0-9a-f]+ <([^>]+)>:',l)
        if m: cur=m.group(1).split('.')[0]; d.setdefault(cur,[]); continue
        if cur and '\t' in l:
            i=l.split('\t',1)[1]
            i=re.sub(r'<[^>]*>','',i); i=re.sub(r'\b[0-9a-f]{5,}\b','A',i); i=re.sub(r'-?0x[0-9a-f]+','N',i); d[cur].append(re.sub(r'#.*','',i).strip())
    return {k:hash('\n'.join(v)) for k,v in d.items()}
def fold(a):
    m=collections.Counter()
    for p in ps:
        c=f'{a}-p{p}'; s=syms(c); k=[x[0] for x in s]
        for ip,n in t[c].items(): m['[kernel]' if ip>>47 else s[bisect.bisect_right(k,ip)-1][2]]+=n*K/len(ps)
    return m
B=fold(base); cb=code(f'{base}-p{ps[0]}',None); tot=sum(B.values())
for a in arms:
    A=fold(a); ca=code(f'{a}-p{ps[0]}',None)
    same=[f for f in set(A)|set(B) if f!='[kernel]' and cb.get(f)==ca.get(f) and f in cb]
    ds=sum(A[f]-B[f] for f in same); dk=A['[kernel]']-B['[kernel]']; d=sum(A.values())-tot
    print(f'{a:8s} total {d:+7.0f} ({d/tot*100:+.2f}%)  same code {ds:+7.0f} ({ds/tot*100:+.2f}%)  kernel {dk:+6.0f}  changed code {d-ds-dk:+7.0f} ({(d-ds-dk)/tot*100:+.2f}%)')
    print('     ',', '.join(f'{f} {A[f]-B[f]:+.0f}' for f in sorted(same,key=lambda f:-abs(A[f]-B[f]))[:9]))
