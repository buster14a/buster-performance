# pairtable.py SEEDED4 PLAIN SEEDED6 PLAIN6: the design's table. Each version in builds with other numbers of stores, and in plain ones
import collections,statistics as st,math,sys
L=['lua.arithmetic','lua.calls','lua.closures','lua.strings','lua.tables']; Q=(L,['st'],['rad'],['link'])
def load(f):
    D=collections.defaultdict(list)
    for l in open(f):
        p=l.split()
        if p and p[0][0]!='#':
            assert p[3]=='0',l
            D[(p[0],p[1],p[9])].append(int(p[4]))
    return D
def cell(D,q,a,b):
    seeds=sorted({k[2] for k in D},key=int); f=lambda y,s:sum(st.mean(D[(p,y,s)]) for p in q)
    r=[100*(f(a,s)-f(b,s))/f('T',s) for s in seeds if all(D[(p,y,s)] for p in q for y in (a,b,'T'))]
    v=st.mean(r); return '%s ±%.1f'%('0.0' if abs(v)<0.05 else '%+.1f'%v,st.stdev(r)/math.sqrt(len(r))),len(r)
F=[load(x) for x in sys.argv[1:5]]
R=[('**Steps 4, 2 and 3**','U34q','T',0),('Step 4 alone','Q4','T',2),('Steps 4 and 2','U24q','T',0),('Step 2 alone','U','T',0),('Step 2 on top of 4','U24q','Q4',2),('Step 3 on top of both','U34q','U24q',0)]
print('| | Builds | Lua, 5 scripts | speedtest1 | `radbin` | `radlink` |\n| --- | --- | ---: | ---: | ---: | ---: |')
n=set()
for name,a,b,k in R:
    for w in (0,1):
        c=[cell(F[k+w],q,a,b) for q in Q]; n|={x[1] for x in c}; bold=name.startswith('**')
        print('| %s | %s | %s |'%('' if w else name,('seeded','plain')[w],' | '.join('**%s**'%x[0] if bold and i<2 else x[0] for i,x in enumerate(c))))
print('seeds:',n,file=sys.stderr)
for w in (0,1):
    for v,k in (('U34q',0),('Q4',2)): print(('seeded','plain')[w],v,', '.join('`%s` %s'%(p[4:],cell(F[k+w],[p],v,'T')[0]) for p in L),file=sys.stderr)
