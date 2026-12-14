from pathlib import Path
from collections import defaultdict
from statistics import median
import csv,sys
root=Path(sys.argv[1]);ref={int(w[0]):w[-1] for l in Path(sys.argv[2]).read_text().splitlines() if (w:=l.split())};rows=[]
for pad in range(0,64,16):
 data=defaultdict(dict); path=root/f'{pad}.tsv'
 if not path.is_file():continue
 for ln in path.read_text().splitlines():
  s,r,n,reps,ns,h=ln.split();r,n=int(r),int(n);assert h==ref[n] and int(reps)>0 and float(ns)>0 and r not in data[n,s];data[n,s][r]=float(ns)
 assert sum(map(len,data.values()))==500
 checks=(root/f'{pad}.verify').read_text().splitlines();assert len(checks)==100 and all(w[-1]==ref[int(w[2])] for ln in checks if (w:=ln.split()))
 for (n,s),v in sorted(data.items()):
  if s not in ('zero_first','size_first'):continue
  for base in ('scalar','group'):
   pct=[100*(v[k]/data[n,base][k]-1) for k in v];assert len(pct)==5;rows.append([pad,n,s,base,median(pct),min(pct),max(pct)])
with Path(sys.argv[3]).open('w') as f:
 w=csv.writer(f,delimiter='\t',lineterminator='\n');w.writerow(['entry_mod64','length','variant','reference','median_paired_pct','min_paired_pct','max_paired_pct']);w.writerows(rows)
