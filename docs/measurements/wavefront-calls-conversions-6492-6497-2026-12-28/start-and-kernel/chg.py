# chg.py DIR FILE RUNS A B N: cycles (thousands, mean of the placements, and their standard error) of functions whose code differs, by function
import sys,re,subprocess,bisect,collections,statistics as st
D,F,R,A,B,N=sys.argv[1:7]
T=open('/tmp/claude-0/s/459211951832/scratchpad/perf/docs/measurements/wavefront-calls-conversions-6492-6497-2026-12-28/cost/tools/unch.py').read()
src=T.split('def code(')[0].replace("base=sys.argv[1:5]; arms=sys.argv[5:]","base=sys.argv[1:5]; arms=[]").replace('D,F,R,base','D,F,R,base',1)
sys.argv=['x',D,F,R,A]; exec(src)
exec('def code('+T.split('def code(')[1].split('\ndef ' )[0].split('\nK=')[0].split('\nfor ')[0]) if False else None
def code(x,s):
    out=subprocess.run(['objdump','-d','--no-show-raw-insn',f'{D}/{x}'],capture_output=True,text=True).stdout
    d={};cur=None
    for l in out.split('\n'):
        m=re.match(r'^[0-9a-f]+ <([^>]+)>:',l)
        if m: cur=m.group(1).split('.')[0]; d.setdefault(cur,[]); continue
        f=l.split('\t')
        if cur and len(f)>=2: d[cur].append(re.sub(r'0x[0-9a-f]+|[0-9a-f]{5,}|<.*','',f[1].split('#')[0]).strip())
    return d
ca=code(f'{A}-p{ps[0]}',None); cb=code(f'{B}-p{ps[0]}',None)
def fold(a):
    r=[]
    for p in ps:
        c=f'{a}-p{p}'; s=syms(c); k=[x[0] for x in s]; m=collections.Counter()
        for ip,n in t[c].items(): m['[kernel]' if ip>>47 else s[bisect.bisect_right(k,ip)-1][2]]+=n*K
        r.append(m)
    return r
x,y=fold(A),fold(B); fs=set().union(*x,*y); ch=[f for f in fs if f!='[kernel]' and ca.get(f)!=cb.get(f)]
def d(f): v=[b[f]-a[f] for a,b in zip(x,y)]; return st.mean(v),st.stdev(v)/len(v)**.5
rows=sorted(((d(f),f) for f in ch),key=lambda r:-r[0][0]); print('changed',round(sum(r[0][0] for r in rows)),'functions',len(rows),' unchanged',round(sum(d(f)[0] for f in fs if f not in ch and f!='[kernel]')))
for r in rows[:int(N)]+[None]+rows[-12:]: print('...') if r is None else print(f'{r[0][0]:+7.1f} ±{r[0][1]:4.1f}  {st.mean([a[r[1]] for a in x]):7.1f}  {r[1]}')
