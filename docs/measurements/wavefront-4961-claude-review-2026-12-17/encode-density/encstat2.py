import sys,re,subprocess,collections
for path in sys.argv[1:]:
    out=subprocess.run(["objdump","-d",path],capture_output=True,text=True).stdout
    fn=None; far=collections.Counter(); tot=collections.Counter(); frame={}
    movabs_small=0; rex40=0; n=0; cmp0=0
    for line in out.splitlines():
        m=re.match(r'^[0-9a-f]+ <(.*)>:$',line)
        if m: fn=m.group(1); continue
        m=re.match(r'^\s*[0-9a-f]+:\s+((?:[0-9a-f]{2} )+)\s*(.*)$',line)
        if not m or not m.group(2): continue
        bs=m.group(1).split(); t=m.group(2); n+=1
        if bs[0]=='40' and not re.search(r'%(spl|bpl|sil|dil)\b',t): rex40+=1
        mm=re.match(r'movabs \$0x([0-9a-f]+),',t)
        if mm and int(mm.group(1),16) < 2**31: movabs_small+=1
        if re.match(r'cmp\s+\$0x0,%',t): cmp0+=1
        mm=re.match(r'sub\s+\$0x([0-9a-f]+),%rsp',t)
        if mm: frame[fn]=int(mm.group(1),16)
        for d in re.findall(r'-0x([0-9a-f]+)\(%rbp\)',t):
            v=int(d,16); tot[fn]+=1
            if v>4096: far[fn]+=1
    print(path, "insns",n,"rex40",rex40,"movabs<2^31",movabs_small,"cmp $0",cmp0)
    for f,c in far.most_common(4): print("   far",c,"of",tot[f],f,"frame",frame.get(f))
