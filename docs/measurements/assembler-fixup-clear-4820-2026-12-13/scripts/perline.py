import re,sys,collections
def load(path):
    files={}; cur=None; f=False; cnt=collections.Counter(); sp=collections.Counter(); loop={}
    for line in open(path):
        m=re.match(r'\s*\.file\s+(\d+)\s+"([^"]*)"(?:\s+"([^"]*)")?',line)
        if m:
            name=(m.group(3) or m.group(2)).split('/')[-1]; files[m.group(1)]=name; continue
        if line.startswith('asm_assemble:'): f=True; continue
        if f and line.startswith('.Lfunc_end'): break
        if not f: continue
        m=re.match(r'\s*\.loc\s+(\d+)\s+(\d+)',line)
        if m: cur=(files.get(m.group(1),m.group(1)),int(m.group(2))); continue
        if line.startswith('\t') and re.match(r'\t[a-z]',line):
            cnt[cur]+=1
            if 'Spill' in line or 'Reload' in line: sp[cur]+=1
    return cnt,sp
oc,os_=load(sys.argv[1]); nc,ns=load(sys.argv[2])
shift=lambda c: collections.Counter({((k[0],k[1]-11) if k and k[0]=="assembler.c" and k[1]>5796 else k):v for k,v in c.items()})
nc=shift(nc); ns=shift(ns)
keys=set(oc)|set(nc)
rows=[(k,oc[k],nc[k],os_[k],ns[k]) for k in keys if oc[k]!=nc[k] or os_[k]!=ns[k]]
rows.sort(key=lambda r:-(abs(r[2]-r[1])+abs(r[4]-r[3])))
for k,a,b,c,d in rows[:60]: print(k, 'insns', a,'->',b, 'spills',c,'->',d)
