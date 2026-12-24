# table.py OUT-DIR: medians of each arm for each program and placement, ratios to its base (b for buster's arms, c for clang's), and a 95% interval of
# the ratio of medians by resampling rounds
import sys,glob,re,random,statistics as st
from collections import defaultdict
random.seed(5689); rows=defaultdict(lambda: defaultdict(dict)); bad=0; files=defaultdict(set)
for f in sorted(glob.glob(sys.argv[1]+'/*.p*.txt')):
    name,pad=re.search(r'/(\w+)\.\w+\.p(\d+)\.txt',f).groups()
    for l in open(f):
        if l.startswith('# files'): v=l.split(); files[name].add(' '.join(v[3:])); continue
        if l.startswith('#'):
            if 'FAIL' in l: print('FAIL',f,l.strip()); bad+=1
            continue
        v=l.split()
        if v[2]!='0': print('exit',f,l.strip()); bad+=1; continue
        if v[1]=='0': continue
        s,a=v[0].split(':') if ':' in v[0] else ('',v[0])
        rows[name,int(pad)].setdefault(a,{}).setdefault(int(v[1]),[]).append([int(x) for x in v[3:7]])
print('| Program | Arm | M cycles | to its base | 95% interval | M instructions | M mispredicts |\n| --- | --- | ---: | ---: | --- | ---: | ---: |')
geo=defaultdict(list)
for name in ('link','rad','st','lua'):
    pads=sorted(p for n,p in rows if n==name)
    if not pads: continue
    for a in ('b','B','s','c','C','n','d'):
        if a not in rows[name,pads[0]]: continue
        base='b' if a in 'bBs' else 'c'
        tot=lambda p,x,i: {r:sum(v[i] for v in vs) for r,vs in rows[name,p][x].items()}
        med=lambda d,rs=None: st.median(d.values() if rs is None else [d[r] for r in rs])
        ratio=st.mean(med(tot(p,a,0))/med(tot(p,base,0)) for p in pads)
        tot2={p:(tot(p,a,0),tot(p,base,0)) for p in pads}; boot=[]
        for _ in range(2000):
            z=[]
            for p in pads:
                x,y=tot2[p][0],tot2[p][1]
                rs=random.choices(list(x),k=len(x)); z.append(st.median(x[r] for r in rs)/st.median(y[r] for r in rs))
            boot.append(st.mean(z))
        boot.sort()
        geo[a].append(ratio)
        cy=st.mean(med(tot(p,a,0)) for p in pads)/1e6; ins=st.mean(med(tot(p,a,1)) for p in pads)/1e6; bm=st.mean(med(tot(p,a,2)) for p in pads)/1e6
        each=' '.join(f'{med(tot(p,a,0))/med(tot(p,base,0)):.4f}' for p in pads)
        print(f'| {name} | {a} | {cy:,.1f} | {ratio:.4f} ({each}) | {boot[50]:.4f} to {boot[1949]:.4f} | {ins:,.1f} | {bm:.2f} |')
print('geometric means:',{a:(round(st.geometric_mean(v),4),len(v)) for a,v in geo.items()},'bad',bad,'files',{k:len(v) for k,v in files.items()})
