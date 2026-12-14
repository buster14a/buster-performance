import sys,re
counts={}
for line in sys.stdin:
    m=re.match(r'\s*[0-9a-f]+:\s+((?:[0-9a-f]{2} )+)\s*(.*)', line)
    if not m: continue
    b=m.group(1).split(); ins=m.group(2)
    i=0
    while i<len(b) and b[i] in ('66','f2','f3','67','f0','2e','3e','26','64','65','36'): i+=1
    if i+3<len(b) and b[i]=='62':
        ll=(int(b[i+3],16)>>5)&3
        key='LL=%d %s'%(ll, ins.split()[0])
        counts[key]=counts.get(key,0)+1
for k,v in sorted(counts.items()): print(v,k)
