# moved.py BASE HEAD: the hottest functions whose place in the page moves by more than 64 bytes
import sys
R='/home/user/buster-performance/docs/measurements/wavefront-fixes-6387-2026-12-25/profile-p528.txt'
prof={}
for l in open(R):
    w=l.split()
    if len(w)==4 and w[0][0].isdigit(): prof[w[3]]=float(w[0])
def f(p):
    r={}
    for l in open(p):
        w=l.split()
        if len(w)==4: r.setdefault(w[3],(int(w[0],16),int(w[1],16)))
    return r
tot=sum(prof.values())
for d in ('cc','opt'):
    a=f(sys.argv[1]+'.'+d); b=f(sys.argv[2]+'.'+d)
    rows=[(100*prof[n]/tot,n,b[n][0]-a[n][0]) for n in prof if n in a and n in b and b[n][0]!=a[n][0]]
    rows.sort(reverse=True)
    print(d, 'moved by over 64 bytes: %.1f%%'%sum(r[0] for r in rows if min(r[2]%4096,-r[2]%4096)>64)); print('\n'.join('  %.2f%% %s %+d'%r for r in rows[:18]))
