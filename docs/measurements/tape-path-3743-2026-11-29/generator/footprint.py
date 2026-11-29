# footprint.py CALLGRIND.out: the generator's executed code by 64-byte lines (callgrind --dump-instr=yes
# --compress-pos=no --compress-strings=no): how many lines hold which share of its instructions, and by function.
import re,collections,sys
lines=collections.Counter(); fn=None; fnlines=collections.defaultdict(collections.Counter)
tot=0; skip=False
gen=('tape_cc','tape_x','tape_expr','tape_object','tape_const','tape_imm','tape_class','tape_abi','tape_value')
for l in open(sys.argv[1]):
    if l.startswith('fn='): fn=l[3:].strip(); continue
    if l.startswith('calls='): skip=True; continue
    m=re.match(r'^0x([0-9a-f]+) \d+ (\d+)$',l)
    if m:
        if skip: skip=False; continue
        if fn and fn.startswith(gen):
            a=int(m.group(1),16); c=int(m.group(2))
            lines[a>>6]+=c; fnlines[fn][a>>6]+=c; tot+=c
order=sorted(lines.values(),reverse=True)
acc=0; marks=[0.5,0.8,0.9,0.95,0.99,0.999]; mi=0
print("generator instructions",tot,"distinct 64-byte lines executed",len(order),"=",len(order)*64,"bytes")
for i,c in enumerate(order):
    acc+=c
    while mi<len(marks) and acc>=marks[mi]*tot:
        print("%.1f%% of instructions in %d lines (%d bytes)"%(marks[mi]*100,i+1,(i+1)*64)); mi+=1
rows=[]
for f,c in fnlines.items():
    t=sum(c.values()); o=sorted(c.values(),reverse=True); a=0
    for i,x in enumerate(o):
        a+=x
        if a>=0.95*t: break
    a=0
    for j,x in enumerate(o):
        a+=x
        if a>=0.99*t: break
    rows.append((t,f,len(o),i+1,j+1))
rows.sort(reverse=True)
print("function: M instructions, lines touched / for 95% / for 99%")
print("; ".join("%s %.1f %d/%d/%d"%(f,t/1e6,n,k,k2) for t,f,n,k,k2 in rows[:26]))
