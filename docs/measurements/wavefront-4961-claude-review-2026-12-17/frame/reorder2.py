# As reorder.py, after removing the stores of zero-fill runs (>= 8 consecutive same-register
# 8-byte-stride stores to rbp offsets), i.e. what is left once large-local zeroing is a loop or rep stos.
import sys,re,subprocess,collections
for path in sys.argv[1:]:
    out=subprocess.run(["objdump","-d",path],capture_output=True,text=True).stdout
    fn=None; recs=[]  # (fn, offset, is_run_candidate_info)
    lines=[]
    for line in out.splitlines():
        m=re.match(r'^[0-9a-f]+ <(.*)>:$',line)
        if m: fn=m.group(1); lines.append((fn,None)); continue
        m=re.match(r'^\s*[0-9a-f]+:\s+(?:[0-9a-f]{2} )+\s*(\S.*)$',line)
        if m: lines.append((fn,m.group(1)))
    # mark zero-fill runs
    drop=set(); i=0; n=len(lines)
    while i<n:
        f,t=lines[i]
        mm=re.match(r'mov\s+(%r\w+),(-?)0x([0-9a-f]+)\(%rbp\)$',t or '')
        if not mm: i+=1; continue
        r=mm.group(1); v=int(mm.group(3),16)*(-1 if mm.group(2) else 1); j=i+1
        while j<n:
            m2=re.match(r'mov\s+(%r\w+),(-?)0x([0-9a-f]+)\(%rbp\)$',lines[j][1] or '')
            if not m2 or m2.group(1)!=r: break
            v2=int(m2.group(3),16)*(-1 if m2.group(2) else 1)
            if v2!=v+8*(j-i): break
            j+=1
        if j-i>=8: drop.update(range(i,j))
        i=max(j,i+1)
    fns=collections.defaultdict(collections.Counter)
    for k,(f,t) in enumerate(lines):
        if t is None or k in drop: continue
        for s,d in re.findall(r'(-?)0x([0-9a-f]+)\(%rbp\)',t):
            fns[f][int(d,16)*(-1 if s else 1)]+=1
    tot=today=bound=far=0
    for f,c in fns.items():
        tot+=sum(c.values()); today+=sum(k for o,k in c.items() if -128<=o<=127)
        far+=sum(k for o,k in c.items() if o< -4096)
        keep=sum(k for o,k in c.items() if o>=-40)
        cand=sorted((k for o,k in c.items() if o<-40),reverse=True); bound+=keep+sum(cand[:11])
    print(f"{path} without zero-fill runs: rbp operands {tot}; below -4096 {far} ({100*far/tot:.0f}%); disp8 today {today} ({100*today/tot:.0f}%); best 11-slot reserve {bound} ({100*bound/tot:.0f}%), +{3*(bound-today)} bytes")
