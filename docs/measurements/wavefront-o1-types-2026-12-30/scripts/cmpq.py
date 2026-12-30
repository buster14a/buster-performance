#!/usr/bin/env python3
# cmpq.py BASEDIR NEWDIR [cc|opt|both] [filter]: each unit's object by both drivers. Prints the units that differ.
import sys,os,subprocess,glob,hashlib,tempfile
from concurrent.futures import ThreadPoolExecutor
S="/tmp/claude-0/s/848741719886/scratchpad"; I="/tmp/wf-inputs"; R=os.environ.get("CMPQ_TREE",S+"/wt-split")
base,new=[os.path.abspath(x) for x in sys.argv[1:3]]; which=sys.argv[3] if len(sys.argv)>3 else 'both'; flt=sys.argv[4] if len(sys.argv)>4 else ''
U=[]
def add(name,cwd,flags,src): U.append((name,cwd,flags,src))
for c in ('ctest220','musl1336'):
    L=open(f'{S}/ar/args-{c}').read().split('\n'); fl=[x for x in L if x and not x.endswith('.c') and x!='-c']
    for x in L:
        if x.endswith('.c'): add(c+'/'+'/'.join(x.split('/')[-2:]),S,fl,x)
L=open(f'{S}/ar/args-raddbg').read().split('\n'); fl=[]; skip=False
for x in L:
    if skip: skip=False; continue
    if x=='-o': skip=True; continue
    if x and not x.endswith('.c') and x not in('-c','-O0'): fl.append(x)
for n,s in (('raddbg','../src/raddbg/raddbg_main.c'),('lnk','../src/linker/lnk.c'),('radbin','../src/radbin/radbin_main.c')): add('rad/'+n,I+'/raddebugger/build',fl,s)
q=I+'/corpus/sqlite'
for f in ('sqlite3','shell'): add('sqlite/'+f,q,['-w'],f+'.c')
for d,gl in (('lua','lua/src/*.c'),('zlib','zlib/*.c'),('png','libpng/*.c'),('pcre2','pcre2/src/*.c')):
    for s in sorted(glob.glob(I+'/'+gl)): add(d+'/'+os.path.basename(s),os.path.dirname(s),['-w','-I.','-I'+I+'/zlib','-I'+I+'/libpng','-DHAVE_CONFIG_H','-DPCRE2_CODE_UNIT_WIDTH=8','-DLUA_USE_LINUX'],s)
for s in sorted(glob.glob(R+'/src/samples/compiler/**/*.c',recursive=True)): add('s/'+os.path.relpath(s,R+'/src/samples/compiler'),os.path.dirname(s),['-w'],s)
if flt: U=[u for u in U if flt in u[0]]
T=tempfile.mkdtemp(prefix='cmpq-',dir='/dev/shm')
modes=[('cc','buster-cc',[]),('opt','buster-opt',['--wf-opt','-O2'])]
modes=[m for m in modes if which in (m[0],'both')]
def one(job):
    i,u,m=job; out=[]
    for k,d in enumerate((base,new)):
        o=f'{T}/{i}.{m[0]}.{k}.o'
        try:
            r=subprocess.run([d+'/'+m[1],*u[2],*m[2],'-c',u[3],'-o',o],cwd=u[1],capture_output=True,timeout=10); rc=r.returncode; err=r.stderr.decode(errors='replace')
        except subprocess.TimeoutExpired: rc,err=-99,'timeout'
        b=open(o,'rb').read() if rc==0 and os.path.exists(o) else b''
        out.append((rc,hashlib.sha256(b).hexdigest(),err.strip().split('\n')[0][:200],len(b)))
        if os.path.exists(o): os.unlink(o)
    return u,m,out
n=0; bad=[]; okc=0
with ThreadPoolExecutor(4) as ex:
    for u,m,o in ex.map(one,[(i,u,m) for m in modes for i,u in enumerate(U)]):
        n+=1; okc+=o[0][0]==0
        if o[0][:2]!=o[1][:2] and -99 in (o[0][0],o[1][0]): bad.append((u,m,o))
        elif o[0][:2]!=o[1][:2]:
            for _ in range(3): # __TIME__
                if o[0][:2]!=o[1][:2]: o=one((n,u,m))[2]
            if o[0][:2]!=o[1][:2]: bad.append((u,m,o))
print(f'{n} compiles, {okc} accepted by the base, {len(bad)} differ')
for u,m,o in bad[:60]: print(m[0],u[0],'rc',o[0][0],o[1][0],'size',o[0][3],o[1][3],'|',o[1][2] if o[1][0] else o[0][2])
os.rmdir(T)
