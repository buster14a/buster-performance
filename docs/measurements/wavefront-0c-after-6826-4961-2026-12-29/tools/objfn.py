#!/usr/bin/env python3
# objfn.py NEW.o BASE.o: the functions whose code differs when addresses and distances are left out
import subprocess,sys,re
def dis(o):
    t=subprocess.run(['objdump','-dr','--no-show-raw-insn','-M','intel',o],capture_output=True,text=True).stdout; f={}; c=None
    for l in t.split('\n'):
        m=re.match(r'^[0-9a-f]+ <(.+)>:',l)
        if m: c=m.group(1); f[c]=[]
        elif c and l.strip(): f[c].append(re.sub(r'(\b(?:j\w+|call)\s+)[0-9a-f]+ <([^>+]*).*',r'\1\2',re.sub(r'\s+# .*','',re.sub(r'^\s*[0-9a-f]+:\s*','',l))))
    return f
a,b=dis(sys.argv[1]),dis(sys.argv[2])
for k in list(a)+[x for x in b if x not in a]:
    if a.get(k)!=b.get(k): print(k)
