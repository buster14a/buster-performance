# gaps.py FILE...: user cycles of each arm against T by program, mean over the seeds, with the standard error of that mean and how many seeds are below T
import collections,statistics as st,sys,math
D=collections.defaultdict(list); X={}; arms=[]; bad=0
for f in sys.argv[1:]:
    for l in open(f):
        p=l.split()
        if not p or p[0][0]=='#': continue
        if p[3]!='0': bad+=1; continue
        D[(p[0],p[1],p[9])].append((int(p[4]),int(p[6]),int(p[5])))
        if p[1] not in arms: arms.append(p[1])
arms=['T']+[a for a in arms if a!='T']; seeds=sorted({k[2] for k in D},key=int); P=['lua.arithmetic','lua.calls','lua.closures','lua.strings','lua.tables','st','rad','link']
m=lambda p,a,s,i=0: st.mean(x[i] for x in D[(p,a,s)]) if i else min(x[0] for x in D[(p,a,s)]) if False else st.mean(x[0] for x in D[(p,a,s)])
full=[s for s in seeds if all(D[(p,a,s)] for p in P for a in arms)]
print('seeds',len(full),'failed runs',bad); print('%-16s %8s'%('user cycles','T, M'),*['%19s'%a for a in arms[1:]])
def row(name,get):
    t=[get('T',s) for s in full]; out=[]
    for a in arms[1:]:
        r=[100*(get(a,s)/x-1) for s,x in zip(full,t)]; se=st.stdev(r)/math.sqrt(len(r)) if len(r)>1 else 0
        out.append('%+6.2f ±%4.2f %2d/%-2d'%(st.mean(r),se,sum(x<0 for x in r),len(r)))
    print('%-16s %8.1f'%(name,st.mean(t)/1e6),*['%19s'%o for o in out])
for p in P: row(p,lambda a,s,p=p:m(p,a,s))
row('Lua, all five',lambda a,s:sum(m(p,a,s) for p in P if p.startswith('lua')))
print('instructions:u')
for p in P+['lua']:
    q=[x for x in P if x.startswith('lua')] if p=='lua' else [p]
    f=lambda a:sum(st.mean(m(x,a,s,1) for s in full) for x in q); print('%-16s %8.1f'%(p,f('T')/1e6),*['%+18.2f%%'%(100*(f(a)/f('T')-1)) for a in arms[1:]])
if '-v' in sys.argv: pass
print('spread of T over the seeds:',' '.join('%s %.1f%%'%(p,100*(max(m(p,'T',s) for s in full)/min(m(p,'T',s) for s in full)-1)) for p in P))
