#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
bin=$PWD/${1:?diagnostic compiler}
tag=${2:?source label}
work=/tmp/buster-2546-6b13fa4b/untimed-$tag
out=$PWD/results/untimed-$tag
mkdir -p "$out" "$work" "$work/cache"
export XDG_CACHE_HOME=$work/cache LC_ALL=C
unset BUSTER_ARENA_POOL BUSTER_HUGE_PAGES BUSTER_EXIT_HELPER
cp hello.c "$work/hello.c"
taskset -c 2 "$bin" -static "$work/hello.c" -o "$work/reference" 2> "$out/prepare.txt"
[[ $("$work/reference") == hello ]]
printf 'fresh|cpus=2,capture|%s -static %s/hello.c -o %s/elf\n' "$bin" "$work" "$work" > "$out/replay.list"
taskset -c 2 ./procbench --rounds 31 --out "$out" "$out/replay.list" > "$out/runs.tsv"
cmp "$work/reference" "$work/elf"
printf 'clocked|cpus=2,capture|%s --time-stages -static %s/hello.c -o %s/clocked\n' "$bin" "$work" "$work" > "$out/clocked.list"
taskset -c 2 ./procbench --rounds 31 --out "$out" "$out/clocked.list" > "$out/clocked.tsv"
cmp "$work/clocked" "$work/elf"
python3 - "$out" <<'PYTHON'
from pathlib import Path
from statistics import median
import csv
import sys
out=Path(sys.argv[1])
print('invocation\tmetric\tmedian_ms')
for label,tsv in [('fresh','runs.tsv'),('clocked','clocked.tsv')]:
    rows=[]
    stages=[]
    for path in out.glob('*-'+label+'-0.0.err'):
        text=path.read_text().splitlines()
        lines=[line.split('\t') for line in text if line.startswith('plain-link-ns\t')]
        assert len(lines)==1
        rows.append(list(map(int,lines[0][1:])))
        clocks=[float(c[2]) for line in text if len(c:=line.split('\t'))>2 and c[0]=='time-stage' and c[1] in ('runtime','executable','write')]
        if label=='clocked':
            assert len(clocks)==3
            stages.append(sum(clocks))
    assert len(rows)==31
    for n,name in enumerate(('open','bind','write')):
        print(label,name,f'{median(r[n] for r in rows)/1e6:.4f}',sep='\t')
    print(label,'link',f'{median(sum(r) for r in rows)/1e6:.4f}',sep='\t')
    if stages:
        print(label,'original-stage-sum',f'{median(stages):.3f}',sep='\t')
    data=list(csv.DictReader((out/tsv).open(),delimiter='\t'))
    assert len(data)==31 and all(d['status']=='0' for d in data)
    print(label,'wall',f"{median(int(d['wall_ns']) for d in data)/1e6:.4f}",sep='\t')
PYTHON
