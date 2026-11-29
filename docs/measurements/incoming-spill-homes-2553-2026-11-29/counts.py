from pathlib import Path
from collections import Counter
import csv,gzip,sys
root=Path(sys.argv[1]);out=Path(sys.argv[2]);out.mkdir(exist_ok=True,parents=True)
groups={'edge_moves':'ehx','edge_stores':'Tt','edge_reloads':'Uu','spills':'S','reloads':'L','call_saves':'C','call_restores':'R'}
changes=[]; summary=[]
def counts(d):
 c=Counter(); check=False
 with gzip.open(d/'totals.tsv.gz','rt') as f:
  for ln in f:
   l=ln.rstrip().split('\t')
   if l==['#check','unmatched','0']:check=True
   if len(l)==4 and not l[0].startswith('#'):
    c[l[0],l[1]]+=int(l[3])
 assert check
 return c
for pad in [0,16,32,48]:
 sides={}
 for name in ['speedtest1','arithmetic','calls','tables','strings','closures']:
  dirs=[root/f'{s}-{pad}-{name}' for s in ['base','head']]
  if not all((d/'totals.tsv.gz').exists() for d in dirs):continue
  if name!='speedtest1':assert (dirs[0]/'output').read_bytes()==(dirs[1]/'output').read_bytes()
  else:assert all(b'Verification Hash: 1248168 a7fa3957840af6d608d53fcdd57a125b35385b9d1e813739' in (d/'verify.out').read_bytes() for d in dirs)
  base,head=map(counts,dirs);sides[name]=(base,head)
  for symbol,k in sorted(base.keys()|head.keys()):
   diff=head[symbol,k]-base[symbol,k]
   if diff and any(k in v for v in groups.values()):changes.append([pad,name,symbol,k,base[symbol,k],head[symbol,k],diff])
 if len(sides)==6:sides['lua-five-sum']=tuple(sum((c[j] for n,c in sides.items() if n!='speedtest1'),Counter()) for j in range(2))
 for name,(base,head) in sides.items():
  line=[pad,name]
  for tags in groups.values():line.append(sum(head[k]-base[k] for k in base.keys()|head.keys() if k[1] in tags))
  summary.append(line)
for name,header,rows in [('traffic',['padding','workload',*groups],summary),('sites',['padding','workload','function','tag','base','head','change'],changes)]:
 with (out/(name+'.tsv')).open('w') as f:csv.writer(f,delimiter='\t',lineterminator='\n').writerows([header,*rows])
