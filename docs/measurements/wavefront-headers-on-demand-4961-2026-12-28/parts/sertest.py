# sertest.py REPO SERIES.json OUT [NAME...]: exports each tree and builds buster-cc, buster-wf, buster-opt, buster-cxx and the optimizer's test
import sys,json,subprocess,os,shlex
from concurrent.futures import ThreadPoolExecutor
R,J,O=sys.argv[1:4]; only=sys.argv[4:]; cl='/root/.cache/buster/toolchain/4444af0bee44de2d/llvm-23.1.4/bin/clang'
host=shlex.split(open('/tmp/claude-0/s/744440734721/scratchpad/loo9/host').read()); jobs=[]
for i,(n,t) in enumerate(json.load(open(J)),1):
    if only and n not in only: continue
    d=f'{O}/{i:02d}-{n}'; os.makedirs(d,exist_ok=True); a=subprocess.Popen(['git','archive',t,'src/buster','src/tests'],cwd=R,stdout=subprocess.PIPE); subprocess.run(['tar','-x','-C',d],stdin=a.stdout,check=True)
    for k,src in (('cc','src/buster/app/cc.c'),('wf','src/tests/compiler/driver.c'),('opt','src/buster/app/opt.c'),('cxx','src/buster/app/cxx.c'),('test','src/tests/compiler/opt/opt.c')): jobs.append((d,k,src))
def one(j):
    d,k,src=j; fl=open(d+'/src/buster/app/drivers.flags').read().split('\n'); get=lambda x:shlex.split(next(l[len(x)+1:] for l in fl if l.startswith(x+' ')))
    if k=='test': cmd=[cl,'-std=c17','-O1',*host,'-fno-strict-aliasing','-Wall','-Wextra','-Werror','-Wno-unused-function','-Isrc',src,'-o',d+'/buster-test','-lm']
    else: cmd=[cl,*host,*get(f'buster-{k} compile'),'-Isrc',src,'-o',f'{d}/buster-{k}',*get(f'buster-{k} link')]
    r=subprocess.run(cmd,cwd=d,capture_output=True,text=True)
    if r.returncode==0 and k=='test': r=subprocess.run([d+'/buster-test','--opt1'],capture_output=True,text=True)
    return f'{os.path.basename(d)} {k}: '+('ok' if r.returncode==0 else 'FAILED '+' | '.join([l for l in (r.stderr+r.stdout).split('\n') if 'error' in l or 'FAIL' in l][:3])[:300])
with ThreadPoolExecutor(4) as e:
    for r in e.map(one,jobs):
        if not r.endswith(': ok'): print(r,flush=True)
print(len(jobs),'builds')
