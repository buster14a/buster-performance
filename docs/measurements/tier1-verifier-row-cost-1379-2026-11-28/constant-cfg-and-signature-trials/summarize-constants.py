import re
import statistics
import sys
from pathlib import Path

root = Path(sys.argv[1])
six = {'ir_check_rows','ir_check_dominance','ir_cfg_validated','ir_check_graph','tier1_liveness_validate_plan','ir_check_shape'}
expanded = six | {'ir_check_joins','ir_optimize_check_reachable'}
def profile(path, names):
    data=path.read_text()
    total=int(re.search(r'Event count \(approx\.\): (\d+)',data)[1])
    periods=0
    for r in re.finditer(r'^\s*\d+(?:\.\d+)?%\s+\d+\s+(\d+)\s+\[\.\] (\S+)',data,re.M):
        if r[2].split('.')[0] in names:
            periods+=int(r[1])
    return 100*periods/total
def counters(path):
    return {cols[2]:int(cols[0]) for line in path.read_text().splitlines() if len(cols:=line.split(',')) > 2}
for workload in ['sqlite','lua']:
    ratios={}
    for side in ['base','head']:
        ratios[side]=[counters(root/f'stat-{side}-{workload}-{r}.stat') for r in range(1,6)]
        for symbols in [six,expanded]:
            print(workload,side,'six' if symbols==six else 'expanded',*[f'{profile(root/f"profile-{side}-{workload}-{r}.report",symbols):.2f}' for r in (1,2)])
    for key in ['cycles:u','instructions:u']:
        pct=100*(statistics.median(h[key]/b[key] for b,h in zip(ratios['base'],ratios['head']))-1)
        print(workload,key,f'{pct:+.3f}%')
    digests={p.read_text().split()[0] for p in root.glob(f'*-*-{workload}-*.sha256')}
    assert len(digests)==1,(workload,digests)
    print('object',workload,digests.pop())
