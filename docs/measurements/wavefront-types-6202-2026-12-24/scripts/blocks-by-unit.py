import subprocess,re,glob,collections,os
P='/usr/lib/llvm-23/bin/llvm-profdata'
def load(f):
    subprocess.run([P,'merge','-o','/tmp/u.pd',f],capture_output=True)
    t=subprocess.run([P,'show','--all-functions','--counts','/tmp/u.pd'],capture_output=True,text=True).stdout
    c=collections.Counter(); e=collections.Counter(); fn=None
    for l in t.splitlines():
        m=re.match(r'  (\S.*):$',l)
        if m and m.group(1)!='Counters': fn=re.sub(r'^.*[;:]','',m.group(1)); continue
        m=re.match(r'\s+Block counts: \[(.*)\]',l)
        if m and fn: c[fn]+=sum(int(x) for x in m.group(1).split(',') if x.strip())
        m=re.match(r'\s+Function count: (\d+)',l)
        if m and fn: e[fn]+=int(m.group(1))
    return c,e
r=[]
for f in sorted(glob.glob('/dev/shm/pgu/base.*.profraw')):
    n=f.split('.')[-2]; a,_=load(f); b,e=load(f.replace('base.','head2.')); r.append((sum(b.values())-sum(a.values()),n,sum(a.values()),b['wf_type_promote']+b['wf_type_arithmetic'],e['wf_type_promote'],e['wf_type_arithmetic']))
r.sort(reverse=True); print('sum of differences',sum(x[0] for x in r),'of',sum(x[2] for x in r))
for x in r[:10]: print(x)
import statistics; print('median per unit',statistics.median(x[0] for x in r),'of median',statistics.median(x[2] for x in r))
