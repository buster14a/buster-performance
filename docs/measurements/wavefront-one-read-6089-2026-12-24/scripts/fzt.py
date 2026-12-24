#!/usr/bin/env python3
# fzt.py DIR CC MAINOPT OPT: which of the fuzzer's findings in DIR are real: OPT accepts what MAINOPT or CC refuses and clang refuses,
# or refuses what clang accepts, or crashes. The rest is counted.
import sys,glob,os,subprocess,re,collections
from concurrent.futures import ThreadPoolExecutor
S='/tmp/claude-0/s/895168080754/scratchpad'; D,CC,M,O=sys.argv[1:5]
where={}
for r,_,fs in os.walk(S+'/B2/tests/wavefront'):
    for f in fs:
        if f.endswith('.c'): where.setdefault(f[:-2],r)
def run(c):
    try:
        r=subprocess.run(c,capture_output=True,text=True,timeout=20); m=[l for l in r.stderr.split('\n') if 'takes -O0' not in l]
        return r.returncode,re.sub(r'^.*compile failed \([^)]*\): ','',m[0] if m else '')[:110]
    except subprocess.TimeoutExpired: return -99,'hangs'
def one(f):
    b=re.sub(r'-\d+-\d+\.c$','',os.path.basename(f)); I='-I'+where.get(b,'/'); o=f+'.z.o'
    c=run(['clang','-std=gnu17',I,'-w','-fsyntax-only',f]); a=run([CC,I,'-w','-c',f,'-o',o]); m=run([M,'-O2',I,'-w','-c',f,'-o',o]); n=run([O,'-O2',I,'-w','-c',f,'-o',o])
    if os.path.exists(o): os.remove(o)
    k='crash' if n[0] not in (0,1) else 'lost' if n[0]==0 and c[0]!=0 and (m[0]==1 or a[0]==1) else 'too strict' if n[0]==1 and c[0]==0 and (m[0]==0 or a[0]==0) else 'fine'
    return k,f,c,a,m,n
fs=[f for f in sorted(glob.glob(D+'/*-*.c')) if 'track2_hand' not in f]
with ThreadPoolExecutor(4) as x: R=list(x.map(one,fs))
print(collections.Counter(r[0] for r in R))
for k,f,c,a,m,n in R:
    if k!='fine': print(k,os.path.basename(f),'| clang',c[0],'| cc',a,'| main',m,'| opt',n)
