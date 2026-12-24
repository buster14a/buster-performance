# table2.py OUT2-DIR: hold2.sh's runs. One ratio for each hold and placement: the constants' two files to the base's two, each file by the median of its
# rounds; then their mean and a 95% t interval. "control" is the same arithmetic with the base's two files against each other.
import sys,glob,re,math,statistics as st
from collections import defaultdict
T={3:3.182,7:2.365,11:2.201,15:2.131}
r=defaultdict(lambda: defaultdict(list)); bad=0; files=defaultdict(set)
for f in sorted(glob.glob(sys.argv[1]+'/*.h*.txt')):
    name,hold=re.search(r'/(\w+)\.(h\d+)\.txt',f).groups()
    for l in open(f):
        v=l.split()
        if l.startswith('# files'): files[name].add(' '.join(v[3:])); continue
        if l.startswith('#'): bad+='FAIL' in l; continue
        if v[2]!='0': bad+=1; continue
        if v[1]!='0': b,p,c=v[0].split('.'); r[name,hold,int(p)][b,c].append([int(x) for x in v[3:7]])
med=lambda x,i: st.median(v[i] for v in x)
print('| Program | M cycles, base | constants to base | 95% interval | by placement 0, 16, 32, 48 | control | spread of the base\'s files | instructions | mispredicts |\n| --- | ---: | ---: | --- | --- | ---: | ---: | ---: | ---: |')
means=[]
for name in ('link','rad','st'):
    ks=sorted(k for k in r if k[0]==name)
    if not ks: continue
    side=lambda k,b,i: st.mean(med(r[k][b,c],i) for c in '12')
    q=[side(k,'s',0)/side(k,'b',0) for k in ks]; ctl=[med(r[k]['b','2'],0)/med(r[k]['b','1'],0) for k in ks]
    h=T.get(len(q)-1,9)*st.stdev(q)/math.sqrt(len(q)); m=st.mean(q); means.append((m,h))
    allb=[med(r[k]['b',c],0) for k in ks for c in '12']
    by=[st.mean(x for x,k in zip(q,ks) if k[2]==p) for p in (0,16,32,48)]
    ins=st.mean(side(k,'s',1)/side(k,'b',1) for k in ks); bm=st.mean(side(k,'s',2)/side(k,'b',2) for k in ks)
    print(f'| {name} | {st.mean(allb)/1e6:,.1f} | {m:.4f} | {m-h:.4f} to {m+h:.4f} | {" ".join(f"{x:.4f}" for x in by)} | {st.mean(ctl):.4f} | {(max(allb)/min(allb)-1)*100:.1f}% | {ins:.4f} | {bm:.4f} |')
if len(means)==3:
    l=sum(math.log(m) for m,_ in means)/4; h=math.sqrt(sum((h/m)**2 for m,h in means))/4
    print(f'\nGeometric mean of the four programs, Lua at 1: {math.exp(l):.4f} ({math.exp(l-h):.4f} to {math.exp(l+h):.4f})')
print('runs that failed',bad,'; different outputs',{k:len(v) for k,v in files.items()},'; holds and placements',len(r))
