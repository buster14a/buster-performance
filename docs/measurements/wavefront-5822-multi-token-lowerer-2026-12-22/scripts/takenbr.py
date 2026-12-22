# takenbr.py BIN BUILD "CORPORA" [N]: conditional branches by the taken executions a better block order could remove (taken minus not taken), from the aggregated branch records.
import sys,subprocess,collections,bisect,re
binf,b,cs=sys.argv[1:4]; top=int(sys.argv[4]) if len(sys.argv)>4 else 30
B=collections.Counter(); F=collections.Counter(); W={}
for c in cs.split():
    L=[l.split() for l in open('bolt/out/lbr/%s_%s_cc.agg'%(b,c))]; t=sum(int(x[3]) for x in L if x[0]=='B'); w=1e6/t
    for x in L:
        if x[0]=='B': B[int(x[1],16)]+=w*int(x[3])
        else: F[int(x[1],16),int(x[2],16)]+=w*int(x[3])
dis=subprocess.run(['objdump','-d','--no-show-raw-insn',binf],capture_output=True,text=True).stdout
jcc=[]; jmp=set(); fn=''; own={}
for l in dis.split('\n'):
    m=re.match(r'^[0-9a-f]+ <(.+)>:',l)
    if m: fn=m.group(1); continue
    t=l.split('\t')
    if len(t)<2: continue
    op=t[1].split()
    if not op: continue
    a=int(t[0].strip().rstrip(':'),16)
    if op[0].startswith('j') and not op[0].startswith('jmp'): jcc.append(a); own[a]=(fn,op[1] if len(op)>1 else '')
    elif op[0].startswith('jmp'): jmp.add(a); own[a]=(fn,'')
N=collections.Counter()
for (s,e),n in F.items():
    i=bisect.bisect_left(jcc,s)
    while i<len(jcc) and jcc[i]<e: N[jcc[i]]+=n; i+=1
T=sum(B.values()); tc=sum(B[a] for a in jcc); tj=sum(B[a] for a in jmp)
r=[]
for a in jcc:
    fw=int(own[a][1],16)>a if re.match(r'^[0-9a-f]+$',own[a][1]) else True
    if B[a]>N[a] and fw: r.append((B[a]-N[a],a,B[a],N[a]))
r.sort(reverse=True); R=sum(x[0] for x in r)
print('taken branches: conditional %.1f%%, jmp %.1f%%, rest call/ret/indirect; removable forward ones %.1f%% of all taken, %d sites'%(100*tc/T,100*tj/T,100*R/T,len(r)))
s=0; q=[.25,.5,.75,.9]
for i,x in enumerate(r,1):
    s+=x[0]
    while q and s>=q[0]*R: print('  %.0f%% in %d sites'%(100*q.pop(0),i))
f=collections.Counter()
for x in r: f[own[x[1]][0]]+=x[0]
print('by function: '+', '.join('%s %.1f%%'%(k,100*v/R) for k,v in f.most_common(25)))
for x in r[:top]: print('%x %-34s taken %6.0f not %6.0f  %.2f%% of removable'%(x[1],own[x[1]][0],x[2],x[3],100*x[0]/R))
