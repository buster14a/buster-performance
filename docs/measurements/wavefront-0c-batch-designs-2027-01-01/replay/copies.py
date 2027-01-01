#!/usr/bin/env python3
"""copies.py IN.i OUT.c K J [GROUP [NAMES]]: preprocessed C with K copies of each function definition behind it (GROUP > 1: behind each run of
GROUP definitions), named NAME__rN. The first J are external, so the compiler lowers them. The others are `static inline` and never used: it
reads and keeps them and lowers none. So all J of one K have the same text but for that word, and differ in the work of lowering alone.
NAMES is a file of function names, one a line: only their copies are lowered, and a definition that it lacks is copied as kept text."""
import re,sys
src=open(sys.argv[1]).read(); k=int(sys.argv[3]); lowered=int(sys.argv[4]); group=int(sys.argv[5]) if len(sys.argv)>5 else 1
names=set(open(sys.argv[6]).read().split()) if len(sys.argv)>6 else None
tok=re.compile(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|[A-Za-z_]\w*|[{}();=]|\n#[^\n]*')
depth = par = start = pos = n = skipped = 0
name = lastid = None
eq = inner = isfn = False
out, pend = [], []
def flush():
    global pend
    for r in range(1,k+1):
        for a,nm,ns,ne,b in pend:
            head=re.sub(r'\b(static|extern|inline|__inline|__inline__|__forceinline)\b','',src[a:ns])
            out.append('\n'+('              ' if r<=lowered and (names is None or nm in names) else 'static inline ')+' '.join(head.split())+' '+nm+'__r%d'%r+src[ne:b]+'\n')
    pend=[]
for m in tok.finditer(src):
    t=m.group(0)
    if t[0]=='\n':
        if depth==0 and par==0 and name is None: start=m.end()
        continue
    if t[0] in '"\'': continue
    if t=='{':
        if depth==0 and par==0: isfn=name is not None and not eq; body=m.start()
        depth+=1
    elif t=='}':
        depth-=1
        if depth==0 and par==0 and isfn:
            n+=1; end=m.end(); head=src[start:name[1]]
            out.append(src[pos:end]); pos=end
            if re.search(r'always_inline|\bconstructor\b|\balias\b',src[start:body]) : skipped+=1
            else: pend.append((start,name[0],name[1],name[2],end))
            if len(pend)>=group: flush()
            start=end; name=None; eq=False; lastid=None
    elif depth==0:
        if t=='(':
            starred=re.match(r'\s*\*',src[m.end():m.end()+8]) is not None # the declarator of a function that returns a pointer to one
            if name is None and not starred and lastid and (par==0 or inner) and lastid[0] not in('__attribute__','__attribute','__declspec','__asm__','asm','__typeof__','typeof','_Alignas','_Static_assert'): name=lastid
            if par==0: inner=starred
            par+=1
        elif t==')': par-=1
        elif t==';' and par==0: start=m.end(); name=None; eq=False; lastid=None
        elif t=='=' and par==0: eq=True
        elif (par==0 or inner) and name is None and re.match(r'\w',t): lastid=(t,m.start(),m.end())
flush(); out.append(src[pos:]); open(sys.argv[2],'w').write(''.join(out)); print(n,'definitions,',skipped,'not copied',file=sys.stderr)
