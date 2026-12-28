import subprocess,sys,re
def cnt(o):
    t=subprocess.run(['objdump','-dr','--no-show-raw-insn',o],capture_output=True,text=True).stdout
    d={};f=None
    for l in t.split('\n'):
        m=re.match(r'^[0-9a-f]+ <(\w+)>:',l)
        if m: f=m[1]; d[f]=[0,0,0]; continue
        if f is None: continue
        if re.search(r'\tlock ',l): d[f][0]+=1
        elif re.search(r'\txchg +%\w+,.*\(|\txchg +.*\(.*,%',l): d[f][1]+=1
        m=re.search(r'R_X86_64_\w+\s+(__atomic_\w+)',l)
        if m: d[f][2]+=1
    return d
o=[cnt(x) for x in sys.argv[1:]]
for f in sorted(o[0]):
    r=[x.get(f) for x in o]
    print(f,*r, '' if all(sum(x)==sum(r[0]) for x in r) else '  <--')
