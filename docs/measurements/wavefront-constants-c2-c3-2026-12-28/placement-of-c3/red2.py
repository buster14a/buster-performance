import sys,statistics as st
d={}
for l in open(sys.argv[1]):
    f=l.split()
    if len(f)==8 and f[1][0]=='p' and f[2].isdigit(): d.setdefault((f[0],f[1]),{}).setdefault(f[2],[]).append([float(x) for x in f[3:]])
arms=sorted({k[0] for k in d}); P=sorted({k[1] for k in d},key=lambda p:int(p[1:])); base='main'
# an arm's value at a pad: the mean over file copies of the copy's median, of user plus kernel cycles
def val(a,p,i): return st.mean(st.median((x[0]+x[4]) if i==0 else x[i] for x in c) for c in d[a,p].values())
for i,n in ((0,'cycles u+k'),(1,'instructions'),(2,'mispredicts'),(3,'ic misses')):
    print('%-13s'%n+''.join('%8s'%p for p in P)+'    mean  slowest'); print('  main (abs) '+''.join('%8.0f'%(val(base,p,i)/(1 if i==2 else 1000)) for p in P))
    for a in arms:
        if a==base: continue
        r=[val(a,p,i)/val(base,p,i) for p in P]; print('  %-11s'%a+''.join('%8.4f'%x for x in r)+'  %.4f  %.4f'%(st.mean(r),max(r)))
