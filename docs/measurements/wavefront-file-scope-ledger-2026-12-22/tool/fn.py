import sys; from ledger import *
def d(a,b,u,k,n):
    A,C=load(a,u),load(b,u); r=[]
    for f in set(A)|set(C):
        x=A.get(f,[0]*20); y=C.get(f,[0]*20); r.append(((y[2+k]-x[2+k])/1e6,f,x[2+k]/1e6,y[2+k]/1e6,x[0],y[0]))
    r.sort(key=lambda t:-abs(t[0])); return r[:n]
u=sys.argv[1]; k=ST.index(sys.argv[2]); n=int(sys.argv[3])
for c in sys.argv[4:]:
    if ':' in c: a,b=c.split(':')
    else: b=c; a=cs[cs.index(c)-1]
    print(f'-- {u} {a}->{b} #{subj(b)[0]}')
    for t in d(a,b,u,k,n):
        if abs(t[0])>=.04: print(f'  {t[0]:+6.2f}  {t[1]:44} {t[2]:6.2f}->{t[3]:6.2f}  calls {t[4]}->{t[5]}')
