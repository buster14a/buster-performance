#!/bin/bash
# Secondary comparison of repeated invocations of exactly the same frontend and static writer.
set -euo pipefail
cd "$(dirname "$0")"
bin=$PWD/${1:?compiler binary}
tag=${2:?capture label}
out=$PWD/results/warm-driver-$tag
work=/tmp/buster-2546-6b13fa4b/warm-driver-$tag
mkdir -p "$out" "$work" "$work/cache"
export XDG_CACHE_HOME=$work/cache LC_ALL=C BUSTER_EXIT_HELPER=0
unset BUSTER_ARENA_POOL BUSTER_HUGE_PAGES
cp hello.c "$work/hello.c"
taskset -c 2 "$bin" -static "$work/hello.c" -o "$work/reference"
[[ $("$work/reference") == hello ]]
cat > "$out/repeat.gdb" <<'GDB'
set pagination off
set confirm off
set debuginfod enabled off
set disable-randomization off
set startup-with-shell off
break *main
run
disable 1
set $n = (int)$edi
set $v = (char **)$rsi
set $i = 0
while $i < 12
  set $code = ((int (*)(int, char **))main)($n, $v)
  if $code != 0
    quit 1
  end
  set $i = $i + 1
end
quit
GDB
taskset -c 2 gdb -nx -q --batch -x "$out/repeat.gdb" --args "$bin" --time-stages -static "$work/hello.c" -o "$work/repeated" > "$out/gdb.log" 2> "$out/stages.log"
cmp "$work/reference" "$work/repeated"
[[ $("$work/repeated") == hello ]]
python3 - "$out/stages.log" <<'PY'
from pathlib import Path
from statistics import median
import sys
rows=[]
for line in Path(sys.argv[1]).read_text().splitlines():
    f=line.split('\t')
    if f[:2]==['time-stage','runtime']:
        rows.append({})
    if f[:1]==['time-stage'] and f[1] in ('runtime','executable','write'):
        rows[-1][f[1]]=float(f[2])
assert len(rows)==12 and all(len(r)==3 for r in rows), rows
print('iteration\truntime_ms\tbind_ms\twrite_ms\tlink_ms')
for n,row in enumerate(rows,1):
    print(n,*(f'{row[s]:.3f}' for s in ('runtime','executable','write')),f'{sum(row.values()):.3f}',sep='\t')
print('Median of iterations 2-12, ms',f'{median(sum(r.values()) for r in rows[1:]):.3f}',sep='\t')
PY
