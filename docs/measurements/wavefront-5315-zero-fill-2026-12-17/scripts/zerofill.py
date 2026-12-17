# Runs of consecutive same-register stores to rbp offsets 8 bytes apart (the unrolled zeroing of a local
# array or struct); a run of R stores is counted when R >= MIN.
import sys,re,subprocess,collections
MIN=int(sys.argv[1])
for path in sys.argv[2:]:
    out=subprocess.run(["objdump","-d",path],capture_output=True,text=True).stdout
    tot=0; runs=[]; cur=None
    insn_bytes={}
    for line in out.splitlines():
        m=re.match(r'^\s*[0-9a-f]+:\s+((?:[0-9a-f]{2} )+)\s*(\S.*)?$',line)
        if not m: continue
        t=m.group(2) or ''; nb=len(m.group(1).split())
        mm=re.match(r'mov\s+(%r\w+),(-?)0x([0-9a-f]+)\(%rbp\)$',t)
        if re.search(r'\(%rbp\)',t): tot+=len(re.findall(r'\(%rbp\)',t))
        if mm:
            v=int(mm.group(3),16)*(-1 if mm.group(2) else 1); r=mm.group(1)
            if cur and cur[0]==r and v==cur[1]+8: cur=[r,v,cur[2]+1,cur[3]+nb]; continue
            if cur and cur[2]>=MIN: runs.append(cur)
            cur=[r,v,1,nb]
        else:
            if t=='' : continue
            if cur and cur[2]>=MIN: runs.append(cur)
            cur=None
    if cur and cur[2]>=MIN: runs.append(cur)
    ops=sum(r[2] for r in runs); by=sum(r[3] for r in runs)
    sec=subprocess.run(["readelf","-SW",path],capture_output=True,text=True).stdout
    text=int(re.search(r'\]\s+\.text\s+PROGBITS\s+\S+\s+\S+\s+(\S+)',sec).group(1),16)
    print(f"{path}: runs of >= {MIN} stores: {len(runs)}, {ops} stores ({(100*ops/tot if tot else 0.0):.0f}% of {tot} rbp operands), {by} bytes ({(100*by/text if text else 0.0):.1f}% of .text {text}); largest {max((r[2] for r in runs),default=0)}")
