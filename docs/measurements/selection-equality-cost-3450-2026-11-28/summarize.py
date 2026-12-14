from pathlib import Path
from statistics import median
import re
import sys
root=Path(sys.argv[1])
print('corpus\tcase\touter\tbuild\tcycles_per_ir_row\tinstructions_per_ir_row\tpaired_cycle_change_pct\tpaired_instruction_change_pct')
def read(path):
    data={}
    text=path.read_text()
    assert 'mismatches=0 uncovered=0' in text
    for l in text.splitlines():
        if not l.startswith('matrix '): continue
        _, f, r, n, reps, ns, cyc, ins=l.split()
        if int(r):
            key=(int(f),int(r)); assert key not in data
            data[key]=(int(n),int(cyc)/int(reps),int(ins)/int(reps))
    return data
for base in sorted(root.glob('*-base.out')):
    corpus,outer,_=base.stem.split('-')
    control=read(base)
    assert len(control)==(39 if corpus=='c' else 6)*4
    for p in sorted(root.glob(f'{corpus}-{outer}-*.out')):
        side=p.stem.split('-')[2]
        rows=read(p)
        assert rows.keys()==control.keys() and all(v[0]==control[k][0] for k,v in rows.items())
        cases=[[f] for f in sorted({f for f,r in rows})]
        if corpus=='c':cases.append(list(range(7,39)))
        for fs in cases:
            def observations(tab):
                vals=[]
                for r in range(1,5):
                    n,cyc,ins=map(sum,zip(*(tab[f,r] for f in fs)))
                    vals.append((cyc/n,ins/n))
                return vals
            b,h=observations(control),observations(rows)
            case='lua-all-32' if len(fs)>1 else str(fs[0])
            print(corpus,case,outer,side,*(f'{median(v[j] for v in h):.3f}' for j in [0,1]),
                  *(f'{(median(z[j]/a[j] for z,a in zip(h,b))-1)*100:+.3f}' for j in [0,1]),sep='\t')
