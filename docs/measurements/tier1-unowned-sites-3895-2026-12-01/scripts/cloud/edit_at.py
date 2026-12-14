import re,sys,os,shutil
# edit_at.py DIS SDIR OUTDIR FILE FUNC EDITS: copy SDIR's .s files, then edit FUNC's instructions named by their address
# in DIS (the linked binary's disassembly by the same compiler): EDITS is a JSON list of [address, expected text, new
# text or null]. The k-th instruction of FUNC in DIS is the k-th instruction line of FUNC in FILE.s (buster#3895).
import json
dis,sdir,odir,f,fn,edits=sys.argv[1:7]; edits=json.loads(edits)
os.makedirs(odir,exist_ok=True)
for n in os.listdir(sdir): shutil.copy(f'{sdir}/{n}',f'{odir}/{n}')
addrs=[]; on=False
for ln in open(dis):
    m=re.match(r'^([0-9a-f]+) <(.*)>:',ln)
    if m: on=(m.group(2)==fn); continue
    m=re.match(r'^\s*([0-9a-f]+):\s*(\S+)',ln)
    if on and m and m.group(2)!='int3': addrs.append(int(m.group(1),16))
lines=open(f'{odir}/{f}.s').read().split('\n'); s=lines.index(fn+':'); e=next(i for i in range(s,len(lines)) if lines[i].startswith(f'\t.size {fn},'))
ins=[i for i in range(s+1,e) if lines[i].startswith('\t') and not lines[i].startswith('\t.')]
assert len(ins)==len(addrs)
at=dict(zip(addrs,ins))
for a,old,new in edits:
    i=at[int(a,16)]; assert lines[i]==old,(a,lines[i])
    lines[i]='\x00' if new is None else new
open(f'{odir}/{f}.s','w').write('\n'.join(l for l in lines if l!='\x00'))
print(fn,len(edits),'edits')
