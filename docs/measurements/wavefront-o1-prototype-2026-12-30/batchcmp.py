#!/usr/bin/env python3
# batchcmp.py LEVEL BASE NEW...: compile whole corpora in one process per driver and compare every object with BASE's
import sys,os,subprocess,hashlib,glob,shutil,time
from concurrent.futures import ThreadPoolExecutor
S="/tmp/claude-0/s/848741719886/scratchpad"; I="/tmp/wf-inputs"
lvl=sys.argv[1]; D=sys.argv[2:]
def args(c):
    L=[x for x in open(f'{S}/ar/args-{c}').read().split('\n') if x]; return [x for x in L if not x.endswith('.c') and x!='-c'],[x for x in L if x.endswith('.c')]
C={}
for c in ('musl1336','ctest220'): C[c]=(S,*args(c))
lua=sorted(x for x in glob.glob(I+'/lua/src/*.c') if os.path.basename(x) not in('lua.c','luac.c')); C['lua']=(I+'/lua/src',['-w','-I.','-DLUA_USE_LINUX'],lua)
C['pcre2']=(I+'/pcre2/src',['-w','-I.','-DHAVE_CONFIG_H','-DPCRE2_CODE_UNIT_WIDTH=8'],sorted(x for x in glob.glob(I+'/pcre2/src/pcre2_*.c') if 'jit' not in x and 'printint' not in x and 'dftables' not in x and 'ucptables' not in x))
C['png']=(I+'/libpng',['-w','-I.','-I'+I+'/zlib'],sorted(x for x in glob.glob(I+'/libpng/png*.c') if not x.endswith(('pngtest.c','pngtest-all.c'))))
def run(j):
    c,k=j; cwd,fl,src=C[c]; o=f'/dev/shm/bc{os.getpid()}/{c}.{k}'; shutil.rmtree(o,ignore_errors=True); os.makedirs(o)
    # Every unit's object goes beside its number: sources of one name would overwrite each other.
    lk=o+'/s'; os.makedirs(lk); t=time.time()
    r=subprocess.run([D[k],*fl,'--wf-opt',lvl,'-c',*src,'--obj-dir',o] if False else [D[k],*fl,'--wf-opt',lvl,'-c',*src],cwd=o,capture_output=True,timeout=300)
    h={}
    for f in os.listdir(o):
        if f.endswith('.o'): h[f]=hashlib.sha256(open(o+'/'+f,'rb').read()).hexdigest()
    e=r.stderr.decode(errors='replace'); shutil.rmtree(o); return c,k,r.returncode,h,e,len(src),time.time()-t
with ThreadPoolExecutor(3) as ex: R=list(ex.map(run,[(c,k) for c in C for k in range(len(D))]))
B={}
for c,k,rc,h,e,n,t in R:
    if k==0: B[c]=(rc,h,e); print(f'{c}: {n} sources, {len(h)} objects, rc {rc}, {t:.1f}s',e.strip().split('\n')[0][:150])
    else:
        rc0,h0,e0=B[c]; bad=sorted(x for x in h0.keys()|h.keys() if h0.get(x)!=h.get(x))
        print(f'   driver {k}: rc {rc}, {len(h)} objects, {len(bad)} differ {bad[:8]}, messages {"same" if e==e0 else "differ"} {t:.1f}s')
        if e!=e0:
            x=[l for l in e.split('\n') if l not in e0.split('\n')]; print('      ',x[:3])
