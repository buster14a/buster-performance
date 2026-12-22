import subprocess,os,sys
from concurrent.futures import ThreadPoolExecutor
hs=[]
for root in ('/usr/include','/usr/include/x86_64-linux-gnu','/usr/lib/clang/23/include'):
    for d,ds,fs in os.walk(root):
        ds[:]=[x for x in ds if x not in('c++','x86_64-linux-gnu')] if root=='/usr/include' else [x for x in ds if x!='c++']
        for f in fs:
            if f.endswith('.h'): hs.append((os.path.relpath(os.path.join(d,f),root)))
hs=sorted(set(hs)); os.makedirs('t/hdr',exist_ok=True)
def one(a):
    i,h=a; p=f't/hdr/{i}.c'; open(p,'w').write(f'#define _GNU_SOURCE\n#include <stddef.h>\n#include <stdint.h>\n#include <stdio.h>\n#include <{h}>\nint main(void) {{ return 0; }}\n')
    R=[subprocess.run([c+'/buster-wf-cc','-I/usr/include/freetype2','-c',p,'-o',f'{p}.{c}.o'],capture_output=True,text=True,timeout=30) for c in ('base','head')]
    if R[0].returncode==0 and R[1].returncode!=0:
        c=subprocess.run(['clang','-w','-I/usr/include/freetype2','-fsyntax-only',p],capture_output=True,text=True)
        return ('NEWREFUSE',c.returncode,h,R[1].stderr.strip().split('): ',1)[-1][:150])
    if R[0].returncode==0:
        a,b=[open(f'{p}.{c}.o','rb').read() for c in('base','head')]
        return ('SAME' if a==b else 'DIFF',0,h,'')
    return ('BASEREF',0,h,'')
from collections import Counter
C=Counter()
with ThreadPoolExecutor(5) as e:
    for x in e.map(one,enumerate(hs)):
        C[x[0]]+=1
        if x[0] in('NEWREFUSE','DIFF'): print(*x)
print(C)
