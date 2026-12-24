#!/usr/bin/env python3
# sansweep.py SANOPT N SEED: a sample of N units from both operand tables with the sanitizer build: every report and every signal
import sys,random,subprocess,re,multiprocessing as mp,collections,os
S='/tmp/claude-0/s/895168080754/scratchpad'; sys.path.insert(0,S+'/tools'); san,n,seed=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]); sys.argv=['x','a','b']
import errmat,errmat2
jobs=[(errmat.PRE,)+u for u in errmat.units()]+[(errmat2.PRE,)+u for u in errmat2.units()]; random.seed(seed); jobs=random.sample(jobs,n)
D=S+'/sansw'; os.makedirs(D,exist_ok=True)
def one(j):
    pre,name,body,ret=j; w=mp.current_process()._identity[0]; p=f'{D}/w{w}.c'
    m=re.match(r'(.*\(\*)(\).*)',ret); hd=(m.group(1)+'t0(void)'+m.group(2)) if m else ret+' t0(void)'
    open(p,'w').write(pre+hd+' { '+body+(' return 0;' if ret=='int' and not body.startswith('return') else '')+' }\n')
    q=subprocess.run([san,'-O2','--opt-verify','-w','-c',p,'-o',p+'.o'],capture_output=True,text=True,errors='replace',timeout=120)
    r=re.findall(r'(\S+): runtime error: ([^\n]*)|ERROR: AddressSanitizer: (\S+)|(opt-verify[^\n]*)',q.stderr); k=[' '.join(x for x in t if x)[:140] for t in r]
    if q.returncode not in(0,1): k.append(f'exit {q.returncode}: {q.stderr[-200:]}')
    return name,body,k
with mp.Pool(4) as pool: R=pool.map(one,jobs,chunksize=16)
c=collections.Counter(); ex={}
for n_,b,k in R:
    for x in set(k): c[x]+=1; ex.setdefault(x,b)
print(len(R),'units,',sum(1 for r in R if r[2]),'with a report')
for k,v in c.most_common(20): print(v,k,'|',ex[k][:120])
