import re,subprocess,sys
from concurrent.futures import ThreadPoolExecutor
def load(p):
    out=subprocess.run(['llvm-objdump','-d','--no-show-raw-insn','--no-leading-addr',p],capture_output=True,text=True).stdout
    funcs={};cur=None
    for line in out.split('\n'):
        m=re.match(r'^[0-9a-f]+ <(.+)>:$|^<(.+)>:$',line)
        if m:
            cur=(m.group(1) or m.group(2)); funcs.setdefault(cur,[]); continue
        if cur is None or not line.strip(): continue
        t=re.sub(r'#.*$','',line).strip()
        t=re.sub(r'0x[0-9a-f]+\(%rip\)','X(%rip)',t)
        t=re.sub(r'^(j\w+|call\w*)\s+0x[0-9a-f]+ <([^+>]*)(\+0x[0-9a-f]+)?>',r'\1 \2\3',t)
        t=re.sub(r'\$0x[4-9a-f][0-9a-f]{5}\b','$ADDR',t)
        t=re.sub(r'(?<![\w$])0x[4-9a-f][0-9a-f]{5}\b','ADDR',t)
        if t.startswith('nop') or t.startswith('int3'): continue
        funcs[cur].append(t)
    return funcs
with ThreadPoolExecutor(2) as ex: a,b=ex.map(load,sys.argv[1:3])
same=0;diff=[]
for f in sorted(set(a)|set(b)):
    if a.get(f)==b.get(f): same+=1
    else: diff.append((f,len(a.get(f,[])),len(b.get(f,[]))))
print(f"{same} functions the same, {len(diff)} differ")
for d in diff[:40]: print("  %-50s %6d -> %6d instructions"%d)
