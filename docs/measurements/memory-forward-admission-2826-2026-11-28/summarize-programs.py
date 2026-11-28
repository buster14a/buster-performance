from collections import defaultdict
from pathlib import Path
import re
import sys
from statistics import median

root = Path(sys.argv[1])
issue = sys.argv[2]
sets = defaultdict(dict)
for path in sorted(root.glob('*.txt')):
    bench = path.stem
    assert 'time-runs: done, 0 failed processes' in path.read_text()
    for line in path.read_text().splitlines():
        if not line.startswith('run '):
            continue
        header, values = line.split(': ', 1)
        label = header.split()
        assert label[0] == 'run' and label[2:4] == ['list','1']
        run = int(label[1])
        build = label[4]
        if issue == '2826':
            assert label[5] == 'placement'
            target = 'default-target'
            placement = 16*(int(label[6])-1)
            side = {'tier1':'base','variant1':'candidate'}[build]
        else:
            side, target = build.split('-',1)
            assert side in ('base','head')
            side = 'candidate' if side == 'head' else side
            placement = 0
        match = re.fullmatch(r'([\d.]+) ms wall, .*?, (\d+) user cycles, (\d+) instructions, status 0', values)
        assert match is not None
        key = (target,placement,bench,side)
        assert run not in sets[key]
        sets[key][run] = tuple(float(v) for v in match.groups())
        assert min(sets[key][run]) > 0
for k,v in sets.items():
    assert len(v) == 8
lua = ['arithmetic','calls','tables','strings','closures']
for target, pad, side in sorted({(t,p,s) for t,p,b,s in sets}):
    if all((target,pad,b,side) in sets for b in lua):
        sets[target,pad,'lua-five-sum',side] = {
            r:tuple(map(sum,zip(*(sets[target,pad,b,side][r] for b in lua)))) for r in range(1,9)
        }
print('target\tpad\tworkload\tmetric\tbaseline_median\tcandidate_median\tmedian_paired_change_pct\tpaired_min_pct\tpaired_max_pct')
for (t,p,b,s), control in sorted(sets.items()):
    if s != 'base':
        continue
    variant = sets[t,p,b,'candidate']
    for j, unit in enumerate(['ms_wall','user_cycles','instructions']):
        paired = [(variant[r][j]/control[r][j]-1)*100 for r in range(1,9)]
        print(t,p,b,unit,f'{median(v[j] for v in control.values()):.3f}', f'{median(v[j] for v in variant.values()):.3f}',
              f'{median(paired):+.3f}',f'{min(paired):+.3f}',f'{max(paired):+.3f}',sep='\t')
