# Line reducer: python3 vred.py FILE.c ARM -> FILE.min.c
import subprocess,sys,os,tempfile
S='/tmp/claude-0/s/675215106676/scratchpad'
CMD={'h4':[S+'/bin/h4'],'o0':[S+'/bin/buster-wf-opt','-O0'],'o2':[S+'/bin/buster-wf-opt','-O2']}
src=open(sys.argv[1]).read().split('\n'); arm=sys.argv[2]; d=tempfile.mkdtemp(dir=S)
from concurrent.futures import ThreadPoolExecutor
def bad(lines,i=0):
    b=f'{d}/{i}'; open(b+'.c','w').write('\n'.join(lines)+'\n')
    if subprocess.run(CMD[arm]+['-c',b+'.c','-o',b+'.o'],capture_output=True).returncode: return False
    if subprocess.run(['clang','-w','-fsanitize=undefined,address','-fno-sanitize=alignment,vla-bound','-fno-sanitize-recover=all',b+'.c','-o',b+'.s'],capture_output=True).returncode: return False
    if subprocess.run(['clang','-w','-Werror=return-type','-O0','-fsanitize=memory','-fno-sanitize-recover=all',b+'.c','-o',b+'.m'],capture_output=True).returncode: return False
    if subprocess.run(['clang','-no-pie',b+'.o','-o',b+'.x'],capture_output=True).returncode: return False
    try:
        
        if subprocess.run([b+'.m'],capture_output=True,timeout=5).returncode: return False
        a=subprocess.run([b+'.s'],capture_output=True,timeout=5); x=subprocess.run([b+'.x'],capture_output=True,timeout=5)
    except subprocess.TimeoutExpired: return False
    return a.returncode==0 and (a.stdout!=x.stdout or x.returncode!=0)
assert bad(src)
n=len(src)//2
while n>=1:
    i=0
    while i<len(src):
        cand=[(j,src[:j]+src[j+n:]) for j in range(i,min(len(src),i+4*n),n)]
        with ThreadPoolExecutor(4) as ex: rs=list(ex.map(lambda c: bad(c[1],c[0]),cand))
        for (j,c),ok in zip(cand,rs):
            if ok: src=c; i=j; break
        else: i+=4*n
    n//=2
open(sys.argv[1][:-2]+'.min.c','w').write('\n'.join(src)+'\n'); print('\n'.join(src))
