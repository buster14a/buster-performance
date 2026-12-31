import json,re,subprocess,sys
# reduce-tokens.py REVISION SEED RUN ATTRIBUTED: the invalid program of wf_tokfuzz that only buster-cc accepts, reduced by tokens while clang's message stays the same.
# Drivers and fixtures come from $COV (build-tools.sh, build-fast.sh 121f20e2 cc and opt).
import os
C=os.environ['COV']
B=C+'/bin/121f20e2/'
I=['-I'+C+'/src-a59d6f22/src/samples/compiler/values']
def cc(c,s):
    open('q.c','w').write(s); q=subprocess.run(['timeout','20']+c+I+['-c','q.c','-o','q.o'],capture_output=True,text=True); return q.returncode,q.stderr[:260].strip()
rev,seed,run,att=sys.argv[1:5]
F=[json.loads(x) for x in open(run+'/%s/%s/tokfuzz-values-both/finds.jsonl'%(rev,seed))]
A=[l.split('\t') for l in open(att+'/%s-%s-tokfuzz-values-both.tsv'%(rev,seed)).read().splitlines()[1:]]
case=[p[9] for p in A if p[6]=='fails on H' and p[5]=='split'][0]
t=[x for x in F if x['case'][:200]==case][0]['program']
print('cc',cc([B+'cc'],t),'\nopt',cc([B+'opt','-O2'],t),'\nclang',cc(['clang','-w'],t),'\ngcc',cc(['gcc','-w'],t))
def msg(s): 
    a=cc(['clang','-w'],s); m=re.search(r'error: (.*)',a[1]); return a[0],re.sub(r"'[^']*'",'X',m.group(1))[:40] if m else ''
want=msg(t)
def bad(s): return cc([B+'cc'],s)[0]==0 and msg(s)==want and cc(['gcc','-w'],s)[0]==1
if not bad(t): print('not reducible'); sys.exit()
T=re.findall(r'#[^\n]*\n|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|\w+|\s+|//[^\n]*|/\*.*?\*/|.',t,re.S); T=[x for x in T if not x.startswith('//') and not x.startswith('/*')]
n=len(T)//2
while n>=1:
    i=0; moved=False
    while i<len(T):
        q=T[:i]+T[i+n:]
        if bad(''.join(q)): T=q; moved=True
        else: i+=n
    if not moved or n>1: n//=2
s=''.join(T); print('--- reduced'); print(s); print('opt',cc([B+'opt','-O2'],s)); print('clang',cc(['clang','-w'],s)[1])
