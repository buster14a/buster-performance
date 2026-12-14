from pathlib import Path
from statistics import median
import re,sys
root=Path(sys.argv[1])
for f in sorted(root.glob('*.timing')):
 t=f.read_text()
 if 'done, 0 failed processes' not in t:continue
 pairs={}
 for ln in t.splitlines():
  m=re.match(r'^run (\d+) list 1 (base|head): ([\d.]+) ms wall, .*?, (\d+) user cycles, (\d+) instructions, status 0$',ln)
  if m:pairs[int(m[1]),m[2]]=[float(m[j]) for j in (3,4,5)]
 assert len(pairs)==20
 for i,metric in enumerate(['wall','cycles','instructions']):
  change=[(pairs[r,'head'][i]/pairs[r,'base'][i]-1)*100 for r in range(1,11)]
  print(f.stem,metric,f'{median(change):+.4f}',sum(x<0 for x in change),min(change),max(change))
