import re
import statistics
import sys
from pathlib import Path
r=Path(sys.argv[1] if len(sys.argv)>1 else 'receipts')
def row(file):
    text=file.read_text()
    assert 'corpus: 0 files differ' in text
    m=re.search(r'^  c_tokenize +.*?([\d.]+) cycles/B .*?([\d.]+) instructions/B',text,re.M)
    return tuple(map(float,m.groups()))
print('corpus\tpad\tbase_cycles\thead_cycles\tclang_o3_cycles\tpaired_cycle_change_pct\tbase_instructions\thead_instructions\tclang_o3_instructions')
for corpus in ('tree','file'):
    for pad in (0,16,32,48):
        p=r/f'{corpus}-{pad}-clang-o3.out'
        if not p.exists() or p.stat().st_size==0: continue
        sides=[[row(r/f'{corpus}-{pad}-{i}-{s}.out') for i in range(1,4)] for s in ('base','head')]
        base,head=sides
        clang=row(p)
        c,i=[[statistics.median(v[j] for v in side) for side in sides]+[clang[j]] for j in [0,1]]
        delta=100*(statistics.median(h[0]/b[0] for h,b in zip(head,base))-1)
        print(corpus,pad,*c,f'{delta:+.3f}',*i,sep='\t')
