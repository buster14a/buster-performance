# the fifth qualification's pass rates: the largest of each kind over all rows, and how often two equal builds pass all rows
import re,glob,math
rows={}
for f in glob.glob('/tmp/claude-0/s/807251852245/scratchpad/rates/fifth.*.txt'):
    for l in open(f):
        c=[x.strip() for x in l.split('|')]
        if len(c)>13 and re.match(r'[a-z_]+-[a-z_]+$',c[1]): rows[c[1]]=c
print(len(rows),"rows, not good:",[n for n in rows if rows[n][-2]!='good'])
for k,name in ((5,'1%'),(6,'1.5%'),(7,'2%')):
    p=[(float(c[k].split('%')[0]),max(float(x) for x in re.findall(r'[\d.]+',c[k].split('(')[1])),n) for n,c in rows.items()]
    print(name,"passes at most",max(p)[:1],max(p)[2],"larger bound",max((x[1],x[2]) for x in p))
eq={n:float(c[4].rstrip('%'))/100 for n,c in rows.items()}
print("equal builds pass all rows: %.1f%%, undecided on average %.3f"%(100*math.prod(eq.values()),sum(1-x for x in eq.values())), sorted((round(100*v,1),n) for n,v in eq.items())[:8])
print("found 1.5%:",sorted((float(c[8].rstrip('%')),n) for n,c in rows.items())[:8]); print("found 2%:",sorted((float(c[9].rstrip('%')),n) for n,c in rows.items())[:5])
print("truth at the end, 0%% and 1%%: %.1f %.1f"%(min(float(c[11].rstrip('%')) for c in rows.values()),min(float(c[12].rstrip('%')) for c in rows.values())))
holds={n:float(c[13]) for n,c in rows.items()}
LONG="sqlite_g-default synth_o-default synth_g-default buster_self-default synthcpp_o-default synthcpp_g-default text-buster_self text-synthcpp_g fde-buster_self letter-synth_o letter-buster_self letter-synthcpp_g shared-synth_o grown-synth_o".split()
print("timing of two equal builds: %.0f min"%(sum(h*(61.5 if n in LONG else 21.5) for n,h in holds.items())/60), "holds:",round(sum(h for n,h in holds.items() if n in LONG)+sum(h for n,h in holds.items() if n not in LONG)/4))
