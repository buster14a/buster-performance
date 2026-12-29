# cmp.py FUNC [N]: where the head's count of a function differs from the base's, by source text (needs bwg builds in gb and gh)
import collections,subprocess,sys
fn=sys.argv[1]; N=int(sys.argv[2]) if len(sys.argv)>2 else 25
P=[('/root/t4/sw5cc/head/p0/buster-cc','/tmp/mh.cnt','/root/t4/gh6/buster-cc','/root/t4/tmpsrc/src/buster/compiler/'),('/root/t4/sw5cc/base/p0/buster-cc','/tmp/mb.cnt','/root/t4/gb6/buster-cc','/root/t4/basesrc/src/buster/compiler/')]
r=[]
for exe,cnt,g,src in P:
    o=subprocess.run(['python3','/root/t4/step/lines.py',exe,cnt,fn,g],capture_output=True,text=True).stdout
    f=sys.argv[3] if len(sys.argv)>3 else 'lower.c'
    L=open(src+f).read().split('\n'); t=collections.Counter()
    for l in o.split('\n'):
        a=l.split()
        if not a: continue
        inn=a[1] if len(a)==3 else ''
        i=int(a[0]); t[(L[i-1].strip()[:110] if 0<i<=len(L) else str(i),inn)]+=int(a[-1])
    r.append(t)
h,b=r
d=[(h[k]-b[k],k) for k in set(h)|set(b) if h[k]!=b[k]]
print(fn,sum(x for x,_ in d))
for x,k in sorted(d,key=lambda q:-abs(q[0]))[:N]: print('%+8d %s  [%s]'%(x,k[0],k[1]))
