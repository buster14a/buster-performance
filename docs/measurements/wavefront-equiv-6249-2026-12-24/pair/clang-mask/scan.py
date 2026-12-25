# reads `-print-before=peephole-opt`: masked byte loads whose value another masked instruction uses, with the lane size and origin of both masks
import sys,re,collections
fn=None; defs={}; loads={}; found=collections.Counter(); out=[]; total=0; folded=0
reg=re.compile(r'%(\d+):(\w+)')
def root(r):
    seen=0
    while r in defs and seen<20:
        ln=defs[r]
        m=re.search(r'= (?:COPY|KMOVQkr|KMOVDkr|KMOVWkr|KMOVBkr|KMOVQkk|KMOVDkk|KMOVWkk|KMOVBkk)\s+(?:killed )?(?:undef )?%(\d+)',ln)
        if not m: break
        r=m.group(1); seen+=1
    return r
def flush():
    global total
    for ln in body:
        m=re.match(r'\s*%(\d+):\w+ = (?:nofpexcept )?(\w+)',ln)
        ops=reg.findall(ln)
        if not m: ops=ops
        for r,c in ops[1 if m else 0:]:
            if r in loads:
                masks=[(a,b) for a,b in ops if re.match(r'vk\d+wm',b)]
                lm=loads[r]
                if masks:
                    total+=1
                    same=root(masks[0][0])==root(lm[0])
                    key=(lm[2],lm[1],m.group(2) if m else ln.split()[0],masks[0][1],"SAME" if same else "other")
                    found[key]+=1
                    if same and masks[0][1]!=lm[1]: out.append((fn,key,ln.strip()[:200]))
body=[]
for ln in sys.stdin:
    if ln.startswith("# Machine code for function"):
        fn=ln.split()[5].rstrip(":"); defs={}; loads={}; body=[]
    elif ln.startswith("# End machine code"):
        flush(); body=[]
    else:
        m=re.match(r'\s*%(\d+):(\w+) = (?:nofpexcept )?(\w+)',ln)
        if m:
            defs[m.group(1)]=ln
            if re.match(r'VMOVDQU8Z(128|256)?rmkz?$',m.group(3)):
                k=[(a,b) for a,b in reg.findall(ln) if re.match(r'vk\d+wm',b)]
                loads[m.group(1)]=(k[0][0],k[0][1],m.group(3)); folded+=1
        if '%' in ln: body.append(ln)
print("byte-masked loads",folded,"uses of them by masked instructions",total)
for k,n in found.most_common(40): print(n,k)
print("AFFECTED",len(out))
for o in out[:20]: print(o)
