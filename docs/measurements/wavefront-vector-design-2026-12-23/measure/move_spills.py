# move_spills.py IN.s OUT.s SHIFT: gives each wide spill slot of clang's that only its 64-byte spills and reloads touch a place in static
# memory, SHIFT bytes past a multiple of 64. No frame changes, and nothing else moves. Aligned moves become unaligned ones whatever SHIFT
# is, so two outputs differ only in the addresses. A function that runs again while its slots are in use would break; the objects say so.
import re,sys
src,dst,shift=sys.argv[1],sys.argv[2],int(sys.argv[3])
L=open(src).read().split('\n')
starts=[i for i,l in enumerate(L) if re.match(r'^[A-Za-z_][\w.$]*:',l)]+[len(L)]
stat=dict(functions=0,slots=0,moved=0,left=0); total=0; names=[]
mem=re.compile(r'(-?\d*)\(%rsp\)'); note=re.compile(r'# 64-byte (Folded )?(Spill|Reload)')
for a,b in zip(starts,starts[1:]):
    ann=[i for i in range(a,b) if note.search(L[i]) and mem.search(L[i])]
    if not ann: continue
    off=lambda i:int(mem.search(L[i]).group(1) or 0)
    others=[off(i) for i in range(a,b) if mem.search(L[i]) and i not in ann and 'leaq' not in L[i]]
    slots=sorted({off(i) for i in ann})
    good=[s for s in slots if not any(s-8<o<s+64 for o in others) and not any(o!=s and abs(o-s)<64 for o in slots)]
    place={s:total+64*k for k,s in enumerate(good)}
    for i in ann:
        s=off(i)
        if s in place:
            L[i]=mem.sub('wide_spills+%d(%%rip)'%(place[s]+shift),L[i],1)
            L[i]=re.sub(r'\tvmovap([sd])\t',r'\tvmovup\1\t',L[i]); L[i]=re.sub(r'\tvmovdqa(32|64)\t',r'\tvmovdqu\1\t',L[i]); stat['moved']+=1
        else: stat['left']+=1
    total+=64*len(good); stat['slots']+=len(good); stat['functions']+=bool(good); names.append((L[a].split(':')[0],sum(off(i) in place for i in ann) if False else len(ann)))
L.append('\t.section\t.bss.wide_spills,"aw",@nobits\n\t.p2align\t6\nwide_spills:\n\t.zero\t%d'%(total+64))
open(dst,'w').write('\n'.join(L)); print(dst.split('/')[-1],stat)
