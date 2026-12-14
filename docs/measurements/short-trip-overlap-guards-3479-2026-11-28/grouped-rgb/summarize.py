from collections import defaultdict
from pathlib import Path
from statistics import median,geometric_mean
import sys
receipts=Path(sys.argv[1] if len(sys.argv)>1 else 'receipts')
print('placement','n','scalar_ns','previous_ns','grouped_ns','group_vs_previous_pct','group_vs_scalar_pct',sep='\t')
for p in sorted(receipts.glob('*.tsv'),key=lambda f:int(f.stem)):
 data=defaultdict(dict);expected=defaultdict(set)
 for l in p.read_text().splitlines():
  side,r,n,reps,t,h=l.split();expected[int(n)].add(h)
  if int(r):data[int(n),side][int(r)]=float(t)
 assert len(expected)==25 and all(len(ds)==1 for ds in expected.values())
 for n in sorted(expected):
  ds=[data[n,s] for s in ('scalar','distance','group')]
  assert all(len(d)==4 for d in ds)
  changes=[(median(ds[2][r]/other[r] for r in ds[2])-1)*100 for other in (ds[1],ds[0])]
  print(p.stem,n,*(f'{median(d.values()):.4f}' for d in ds),*(f'{v:+.2f}' for v in changes),sep='\t')
