# sitectx.py DIS NM MISS FUNC TOP BEFORE: the top mispredicting branches of a function with their waits and the instructions before them.
import sys,bisect,collections,re
dis,nm,miss,func,top,before=sys.argv[1:7]; top=int(top); before=int(before)
ins=[]; idx={}; cur=''
for l in open(dis):
    m=re.match(r'^[0-9a-f]+ <(.+)>:',l)
    if m: cur=m.group(1); continue
    m=re.match(r'^\s*([0-9a-f]+):\s+(.*)$',l)
    if m: idx[int(m.group(1),16)]=len(ins); ins.append((int(m.group(1),16),' '.join(m.group(2).split()),cur))
w=collections.defaultdict(list)
for l in open(miss):
    a,x,r=l.split(); w[int(a,16)].append(int(x))
s=[(len(v),a,v) for a,v in w.items() if a in idx and ins[idx[a]][2]==func]
s.sort(reverse=True)
for n,a,v in s[:top]:
    v.sort(); i=idx[a]; print('--- %x n %d wait p10 %d p50 %d p90 %d'%(a,n,v[int(.1*n)],v[n//2],v[int(.9*n)]))
    for j in range(max(0,i-before),min(len(ins),i+2)): print('   %x %s%s'%(ins[j][0],ins[j][1][:90],'   <==' if j==i else ''))
