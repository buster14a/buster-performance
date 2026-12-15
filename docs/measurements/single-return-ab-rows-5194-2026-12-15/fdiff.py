import subprocess, re, sys, glob, os
def funcs(o):
    out=subprocess.run(['objdump','-d','--no-show-raw-insn','-r',o],capture_output=True,text=True).stdout
    fs={}; cur=None
    for l in out.splitlines():
        m=re.match(r'^[0-9a-f]+ <(.*)>:$',l)
        if m: cur=m.group(1); fs[cur]=[]; continue
        if cur and l.strip():
            l=re.sub(r'^\s*[0-9a-f]+:\s*','',l)
            l=re.sub(r'\b[0-9a-f]+ <([^>+]*)(\+0x[0-9a-f]+)?>',r'<\1>',l)
            l=re.sub(r'^\s*[0-9a-f]+: R_','R_',l)
            fs[cur].append(l.strip())
    return fs
for m in sorted(glob.glob('dis/*.main.o')):
    p=m.replace('.main.o','.pr.o'); a=funcs(m); b=funcs(p)
    diff=[(k,len(a.get(k,[])),len(b.get(k,[]))) for k in sorted(set(a)|set(b)) if a.get(k)!=b.get(k)]
    print(os.path.basename(m)[:-7], len(a), 'funcs,', len(diff),'differ')
    for k,x,y in diff: print('   %-60s %5d %5d'%(k[:60],x,y))
