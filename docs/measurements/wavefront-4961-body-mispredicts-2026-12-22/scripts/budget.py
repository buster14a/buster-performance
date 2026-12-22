# budget.py DIS INSNS_M MISSES_K PREFIX: per function: executed instructions, mispredicts, model cycles (26 a miss + insns/6), its calls.
import re,sys,glob,collections,bisect
dis,insn,missk,pat=sys.argv[1],float(sys.argv[2]),float(sys.argv[3]),sys.argv[4]
ops=collections.Counter(); ms=collections.Counter(); lat=collections.Counter()
for f in glob.glob(pat+'*.txt'):
    for l in open(f):
        a,o,b,t,m,w=l.split(); a=int(a,16); ops[a]+=int(o); ms[a]+=int(m); lat[a]+=int(w)
so=insn/sum(ops.values()); sm=missk/sum(ms.values())
fn=''; O=collections.Counter(); M=collections.Counter(); L=collections.Counter(); first={}; calls=collections.Counter(); size=collections.Counter()
want=False
for l in open(dis):
    m=re.match(r'^[0-9a-f]+ <(.+)>:',l)
    if m: fn=m.group(1); want=True; continue
    m=re.match(r'^\s*([0-9a-f]+):\s+(\S+)',l)
    if not m: continue
    a=int(m.group(1),16); O[fn]+=ops.get(a,0); M[fn]+=ms.get(a,0); L[fn]+=lat.get(a,0); size[fn]+=1
    if want: first[fn]=ops.get(a,0); want=False
rows=[]
for f in O:
    i=O[f]*so; m=M[f]*sm; c=m*0.001*(14+(L[f]/M[f] if M[f] else 0))+i/6
    rows.append((c,f,i,m,first.get(f,0)*so*1000))
rows.sort(reverse=True); T=sum(r[0] for r in rows)
print('model total %.1f M cycles'%T)
for c,f,i,m,k in rows[:int(sys.argv[5])]: print('%-42s %6.2f M cyc %5.1f%%  %6.2f M insn  %6.1f K miss  %6.1f K calls  %5.0f insn/call'%(f[:42],c,100*c/T,i,m,k,1000*i/k if k>0.2 else 0))
