from collections import defaultdict
from pathlib import Path
from statistics import median
import re,csv,sys
root=Path(sys.argv[1]);out=Path(sys.argv[2]);vals=defaultdict(dict)
for f in sorted(root.glob('*.txt')):
 t=f.read_text();assert 'done, 0 failed processes' in t
 seen=0
 for l in t.splitlines():
  m=re.match(r'^run (\d+) list 1 (\w+)-(znver5|x86-64): ([\d.]+) ms wall, .*?, (\d+) user cycles, (\d+) instructions, status 0$',l)
  if m:vals[m[3],m[2],f.stem][int(m[1])]=tuple(float(m[i]) for i in (4,5,6));seen+=1
 assert seen==48,(f,seen)
names=['arithmetic','calls','closures','strings','tables']
for a,s in sorted({(a,s) for a,s,w in vals}):
 if all((a,s,n) in vals for n in names):
  vals[a,s,'lua-five-sum']={i:tuple(map(sum,zip(*(vals[a,s,n][i] for n in names)))) for i in range(1,9)}
with out.open('w') as o:
 w=csv.writer(o,delimiter='\t',lineterminator='\n');w.writerow(['target','candidate','workload','metric','base_median','candidate_median','paired_change_pct','pairs_lower','pairs'])
 for (a,s,n),d in sorted(vals.items()):
  if s=='base':continue
  b=vals[a,'base',n];assert len(b)==len(d)==8
  for j,unit in enumerate(['wall_ms','user_cycles','instructions']):
   pairs=[(d[i][j]/b[i][j]-1)*100 for i in range(1,9)]
   w.writerow([a,s,n,unit,median(v[j] for v in b.values()),median(v[j] for v in d.values()),f'{median(pairs):+.4f}',sum(v<0 for v in pairs),8])
