# med2.py FILE...: medians of each arm for each kind, program and placement, and their mean over the placements.
import sys,re,statistics as st
from collections import defaultdict
rows=defaultdict(lambda: defaultdict(list)); key=None; bad=0
for f in sys.argv[1:]:
    for l in open(f):
        if l.startswith('# '):
            m=re.match(r'# (compile|mem|run) (\S+) (\d+) (\d+) (\S+) ',l)
            if m: key=(m[1],m[2],m[5].split('=')[0],int(m[3]))
            if 'FAIL' in l: print(f,l.strip()); bad+=1
            continue
        v=l.split()
        if key is None or len(v)<4: continue
        if v[2]!='0': print('exit',f,l.strip()); bad+=1; continue
        if v[1]=='0': continue
        rows[key][v[0]].append([int(x) for x in v[3:8] if x.isdigit()])
by=defaultdict(dict); hashes=defaultdict(set)
for (kind,name,first,pad),arms in rows.items():
    for a,v in arms.items():
        s,arm=a.split(':') if ':' in a else ('',a)
        d=by[(kind,name+('.'+s if s else ''),first)].setdefault(arm,{})
        if kind=='mem': d[pad]=(st.median(x[0] for x in v),)
        elif kind=='run': d[pad]=(st.median(x[0] for x in v),st.median(x[2] for x in v),st.median(x[4] for x in v),len(v))
        else: d[pad]=(st.median(x[0]+x[1] for x in v),st.median(x[2]+x[3] for x in v),st.median(x[4] for x in v),len(v))
for k in sorted(by):
    arms=by[k]; pads=sorted(set(p for d in arms.values() for p in d))
    print(k[0],k[1],'placements',pads,'rounds',sorted(set(d[p][-1] for d in arms.values() for p in d)) if k[0]!='mem' else '')
    base="z" if "z" in arms else "m12" if "m12" in arms else sorted(arms)[0]
    for a in sorted(arms):
        d=arms[a]; mean=st.mean(d[p][0] for p in d); b=st.mean(arms[base][p][0] for p in arms[base])
        r=[d[p][0]/arms[base][p][0] for p in d if p in arms[base]]
        unit=1024 if k[0]=='mem' else 1e6
        print(f'  {a:4} {mean/unit:9.2f} {"MiB" if k[0]=="mem" else "M cycles"}  to {base}: {st.mean(r):.4f} ({min(r):.4f} to {max(r):.4f})' + ('' if k[0]=='mem' else f'  insn {st.mean(d[p][1] for p in d)/1e6:8.1f} M  bmiss {st.mean(d[p][2] for p in d)/1e6:6.2f} M'))
print('failures',bad)
