# codelines.py EXE CNT EXE2 CNT2 UNITS [N]: about how many 64-byte code lines a unit touches, by function, for two programs
import subprocess,sys,bisect,collections
def load(exe,cnt,U):
    syms=sorted((int(l.split()[0],16),l.split()[2]) for l in subprocess.run(['nm',exe],capture_output=True,text=True).stdout.split('\n') if len(l.split())==3 and l.split()[1] in 'tT')
    ad=[s[0] for s in syms]; m={}
    for l in open(cnt).read().split('\n')[1:]:
        if l:
            a,n=l.split(); a=int(a,16); i=bisect.bisect(ad,a)-1; k=(a>>6,syms[i][1] if i>=0 else '?'); m[k]=max(m.get(k,0),int(n))
    d=collections.Counter(); seen={}
    for (ln,f),n in m.items(): d[f]+=min(1.0,n/U)
    return d
U=int(sys.argv[5]); a=load(sys.argv[1],sys.argv[2],U); b=load(sys.argv[3],sys.argv[4],U)
print('lines a unit: %.0f %.0f %+.0f'%(sum(a.values()),sum(b.values()),sum(b.values())-sum(a.values())))
for k in sorted(set(a)|set(b),key=lambda k:-abs(b[k]-a[k]))[:int(sys.argv[6]) if len(sys.argv)>6 else 30]: print('%7.1f %7.1f %+7.1f %s'%(a[k],b[k],b[k]-a[k],k))
