# shrink.py FILE: greedy replacement of balanced sub-expressions by small ones, statements removed first
import sys,subprocess,re
S='/tmp/claude-0/s/848741719886/scratchpad/'
src='/dev/shm/sh.c'
CR='crash' in sys.argv
def rc(c): return subprocess.run(c,capture_output=True).returncode
def bad(s):
    open(src,'w').write(s)
    if CR: return rc([S+'n5/buster-cc','-w','-c',src,'-o','/dev/shm/sh.o'])<0
    return rc([S+'n5/buster-cc','-w','-c',src,'-o','/dev/shm/sh.o'])==1 and rc([S+'b5/buster-cc','-w','-c',src,'-o','/dev/shm/sh.o'])==0 and rc(['clang','-std=gnu17','-w','-fsyntax-only','-pedantic-errors' if 0 else '-w',src])==0
s=open(sys.argv[1]).read(); assert bad(s)
ch=True
while ch:
    ch=False
    L=s.split('\n')
    i=0
    while i<len(L):
        c='\n'.join(L[:i]+L[i+1:])
        if bad(c): s=c; L=s.split('\n'); ch=True
        else: i+=1
    # balanced groups, longest first
    st=[]; g=[]
    for i,c in enumerate(s):
        if c in '([{': st.append(i)
        elif c in ')]}' and st: g.append((st.pop(),i+1))
    for a,b in sorted(g,key=lambda x:x[0]-x[1]):
        k=s[a]
        for r in {'(':['(3)','(1)'],'[':['[3]'],'{':[]}[k]:
            if len(r)<b-a and bad(s[:a]+r+s[b:]): s=s[:a]+r+s[b:]; ch=True; break
        if ch: break
        inner=s[a+1:b-1]
        if k=='(' and bad(s[:a]+inner+s[b:]): s=s[:a]+inner+s[b:]; ch=True; break
    if not ch:
        for m in re.finditer(r'(\([^()]*\) |\w+ [%+*<|&^-]+ | [%+*<|&^-]+ \w+|sizeof|\(int\)|short h;|char c;|int i;|, \*p = &s|0l)',s):
            c=s[:m.start()]+s[m.end():]
            if bad(c): s=c; ch=True; break
print(s)
