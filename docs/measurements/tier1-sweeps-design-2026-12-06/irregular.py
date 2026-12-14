import sys, re, collections
BR={'BRANCH_FALSE','BRANCH_TRUE'}; JMP={'JUMP','JUMP_VALUE'}
name=None; E=[]
def flush():
    if name is None: return
    n=len(E); targets=collections.defaultdict(list)
    for i,(k,v) in enumerate(E):
        if k in BR or k in JMP: targets[int(v)].append(i)
    loops={}
    for t,s in targets.items():
        b=[x for x in s if x>=t]
        if b: loops[t]=max(b)
    irr=[]
    for h,b in loops.items():
        for t,s in targets.items():
            if h<t<=b and any(x<h or x>b for x in s): irr.append((h,b,t,[x for x in s if x<h or x>b][:3])); break
    # loops overlapping without nesting
    cross=0
    L=sorted(loops.items())
    for i,(h1,b1) in enumerate(L):
        for h2,b2 in L[i+1:]:
            if h2>b1: break
            if b2>b1: cross+=1
    if irr or cross: print(name, 'entries',n,'loops',len(loops),'irregular',irr[:4],'crossing-intervals',cross)
for line in open(sys.argv[1],errors='replace'):
    if line.endswith('(lowered)\n'):
        flush(); name=line.split(': ')[-1].split(' ')[0]; E=[]; continue
    m=re.match(r'^\s*(\d+) ([A-Z_0-9]+)\s+([A-Z0-9]+)\s+(\S*)',line)
    if m: E.append((m.group(2),m.group(4)))
flush()
