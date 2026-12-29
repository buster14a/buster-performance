# lost.py REPO COMMIT...: the blocks that each commit had replaced: are they still main's text? And is that what HEAD has?
import sys,subprocess,re
R=sys.argv[1]
def sh(*a): return subprocess.run(a,cwd=R,capture_output=True,text=True,errors='replace').stdout
F={}
def f(rev,p):
    if (rev,p) not in F: F[(rev,p)]=sh('git','show',rev+':'+p)
    return F[(rev,p)]
for c in sys.argv[2:]:
    d=sh('git','diff','-U0',c+'^',c,'--','src/buster'); p=None; H=[]
    for l in d.split('\n'):
        if l.startswith('--- a/'): p=l[6:]
        elif l.startswith('@@'): H.append((p,[]))
        elif l.startswith('-') and not l.startswith('---') and H: H[-1][1].append(l[1:])
    n=k=0
    for p,ls in H:
        t='\n'.join(ls)
        if not t.strip(): continue
        n+=1; m=t in f('origin/main',p); h=t in f('HEAD',p)
        if not m: k+=1; print('%s %s: a block of %d lines is not in main any more (in HEAD: %s): %s'%(c,p.split('/')[-1],len(ls),h,' | '.join(x.strip() for x in ls[:3])[:200]))
    print(c,sh('git','log','-1','--format=%s',c).strip(),':',n,'blocks,',k,'changed in main since')
