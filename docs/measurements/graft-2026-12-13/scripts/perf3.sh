#!/bin/bash
# buster#4991: the hot lines of one function over 300 small-edit builds of sqlite3.c. Run under exclusive.sh after
# phases3.sh.   perf3.sh SUFFIX FUNCTION
R=~/buster-fast-bench/4991-claude; BIN=$R/bin; W=/dev/shm/graft-4991
G=$BIN/buster-wf-graft$1
cd $W/ph
cat > loop.py <<'PY'
import subprocess, sys
g = sys.argv[1]; extra = sys.argv[2:]
src = open('sqlite3.c', 'rb').read()
anchor = b"\n  if( z==0 ) return 0;"
at = src.index(anchor) + len(anchor)
end = src.index(b"\n", at)
for i in range(300):
    open('sqlite3.c', 'wb').write(src[:at] + b" (void)%d;" % (100 + i) + src[end:])
    subprocess.run(["taskset", "-c", "2", g, "--graft-dir", "cache"] + extra + ["-c", "-w", "sqlite3.c", "-o", "g.o"], check=True)
PY
perf record -q -F 30000 -a -C 2 -o $W/perf3.data -- python3 loop.py $G 2>&1 | tail -2
perf report -i $W/perf3.data --comm buster-wf-graft$1 --stdio --no-children --sort symbol 2>/dev/null | grep -v "^#" | grep -v "^$" | head -14
perf annotate -i $W/perf3.data --stdio -l -s $2 2>/dev/null | grep -E "^\s+[0-9]+\.[0-9]+ " | sort -rn | head -40
