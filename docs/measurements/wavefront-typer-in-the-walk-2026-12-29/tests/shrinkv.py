# shrinkv.py FILE DRIVER: shrinks a unit whose output differs from clang's
import sys,subprocess,re,os
S='/tmp/claude-0/s/848741719886/scratchpad/'; drv=S+sys.argv[2]
open('/dev/shm/sv-m.c','w').write('#include <stdio.h>\nvoid p(int x) { printf("%d ", x); }\nvoid f(int);\nint main(void) { f(1); return 0; }\n'); subprocess.run(['clang','-w','-c','/dev/shm/sv-m.c','-o','/dev/shm/sv-m.o'])
src='/dev/shm/sv.c'
def out(c):
    if subprocess.run(c+['-w','-c',src,'-o','/dev/shm/sv.o'],capture_output=True).returncode: return None
    if subprocess.run(['clang','-no-pie','/dev/shm/sv-m.o','/dev/shm/sv.o','-o','/dev/shm/sv.x'],capture_output=True).returncode: return None
    return subprocess.run(['/dev/shm/sv.x'],capture_output=True,text=True,timeout=5).stdout
def bad(s):
    open(src,'w').write(s); a=out([drv]); 
    if a is None: return False
    b=out(['clang','-std=gnu17']); return b is not None and a!=b
s=open(sys.argv[1]).read(); assert bad(s)
ch=True
while ch:
    ch=False
    L=s.split('\n'); i=0
    while i<len(L):
        c='\n'.join(L[:i]+L[i+1:])
        if bad(c): s=c; L=s.split('\n'); ch=True
        else: i+=1
    for m in re.finditer(r' ?p\([^;]*\);',s):
        c=s[:m.start()]+s[m.end():]
        if bad(c): s=c; ch=True; break
    if ch: continue
    st=[]; g=[]
    for i,c in enumerate(s):
        if c in '([{': st.append(i)
        elif c in ')]}' and st: g.append((st.pop(),i+1))
    for a,b in sorted(g,key=lambda x:x[0]-x[1]):
        k=s[a]; inner=s[a+1:b-1]
        for r in {'(':['(3)','(1)'],'[':['[3]'],'{':[]}[k]+([inner] if k=='(' else []):
            if len(r)<b-a and bad(s[:a]+r+s[b:]): s=s[:a]+r+s[b:]; ch=True; break
        if ch: break
    if not ch:
        for m in re.finditer(r'(\([^()]*\) ?|\w+ [%+*<|&^=-]+ | [%+*<|&^=-]+ \w+|sizeof|\(int\)|short h;|char c;|int i;|, \*p = &s|0l)',s):
            c=s[:m.start()]+s[m.end():]
            if bad(c): s=c; ch=True; break
print(s); bad(s); print('ours',out([drv]),'clang',out(['clang','-std=gnu17']))
