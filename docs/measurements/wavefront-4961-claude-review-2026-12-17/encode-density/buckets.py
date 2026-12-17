import sys,re,subprocess,collections
for path in sys.argv[1:]:
    out=subprocess.run(["objdump","-d",path],capture_output=True,text=True).stdout
    b=collections.Counter(); n=0
    for line in out.splitlines():
        for s,d in re.findall(r'(-?)0x([0-9a-f]+)\(%rbp\)',line):
            v=int(d,16)*(-1 if s else 1); n+=1
            if -128<=v<=127: k='fits8'
            elif v>=-256: k='-256..-129'
            elif v>=-512: k='-512..-257'
            elif v>=-4096: k='-4096..-513'
            else: k='<-4096'
            b[k]+=1
    print(path, n, {k:'%d (%d%%)'%(c,round(100*c/n)) for k,c in b.most_common()})
