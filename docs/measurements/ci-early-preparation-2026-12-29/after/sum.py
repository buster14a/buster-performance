import json,subprocess,statistics as st,collections
G=['git','-C','/home/user/buster']
M={1:'c9bc9002d44b010be71917b8c7b3b02bc70ceee6',2:'ec705ec455703c51f87d8d6204a8f41631505d22',3:'714e26d18544b9d41519eed802a8aca56e6c7a76'}
Q=json.load(open('q-old.json'))+json.load(open('q-new.json')); P=json.load(open('p-old.json'))+json.load(open('p-new.json'))
unknown=[]
def state(x):
    h=x['sha']
    if subprocess.run(G+['cat-file','-e',h+'^{commit}'],capture_output=True).returncode: unknown.append(x['id']); return None
    return max([k for k in M if subprocess.run(G+['merge-base','--is-ancestor',M[k],h],capture_output=True).returncode==0],default=0)
def show(name,v):
    if not v: return
    c=sorted(x['check'] for x in v); f=lambda k:st.median(x[k] for x in v); p=lambda q:c[min(len(c)-1,int(q*len(c)))]
    print(f"{name:26} {len(v):3} runs: check median {st.median(c):.0f}, range {c[0]:.0f}-{c[-1]:.0f}, 90% {p(.9):.0f} | gates at {f('gates'):.0f}, last gate ends {f('last'):.0f} | runner minutes {f('mins'):.1f}")
D=collections.defaultdict(list)
for x in Q: D[state(x)].append(x)
print('CANDIDATES')
for k,n in ((0,'before'),(1,'with #6843'),(2,'and #6891'),(3,'and #6904')): show(n,D[k])
show('with #6843 and any later',D[1]+D[2]+D[3])
for k in (1,2,3): print(k,[(x['id'],round(x['check']),round(x['gates']),round(x['last'])) for x in sorted(D[k],key=lambda x:x['at'])])
print('unknown commit:',len(unknown),[ (x['at'],round(x['check'])) for x in D[None]][:8])
print('PULL REQUESTS'); show('old preparation',[x for x in P if not x['early']]); show('  of them after 07:33',[x for x in P if not x['early'] and x['at']>='2026-12-29T07:33']); show('early preparation',[x for x in P if x['early']])
json.dump([x['id'] for k in (1,2,3) for x in sorted(D[k],key=lambda x:x['at'])],open('ids.json','w'))
import random
random.seed(1)
def ci(a,b):
    a=[x['check'] for x in a]; b=[x['check'] for x in b]; d=sorted(st.median(random.choices(b,k=len(b)))-st.median(random.choices(a,k=len(a))) for _ in range(20000)); return f"{st.median(b)-st.median(a):+.0f} s, 95% [{d[500]:+.0f}, {d[19499]:+.0f}]"
O=[x for x in P if not x['early']]
print('candidates, before -> all three:',ci(D[0],D[3])); print("pull requests, same morning's old -> early:",ci([x for x in O if x['at']>='2026-12-29T07:33'],[x for x in P if x['early']])); print('pull requests, all old -> early:',ci(O,[x for x in P if x['early']]))
print('tail behind the last gate: candidates',st.median(x['check']-x['last'] for x in D[3]),'pull requests',st.median(x['check']-x['last'] for x in P if x['early']))
