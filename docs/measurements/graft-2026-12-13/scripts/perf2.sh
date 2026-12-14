#!/bin/bash
# buster#4991: where a small-edit build of sqlite3.c spends its time (300 builds, each after an edit). Run under
# exclusive.sh after phases.sh (which leaves the cache in $W/ph).   perf2.sh [SUFFIX] [extra graft options]
R=~/buster-fast-bench/4991-claude; BIN=$R/bin; W=/dev/shm/graft-4991
G=$BIN/buster-wf-graft$1; shift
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
perf record -q -F 30000 -a -C 2 -o $W/perf2.data -- python3 loop.py $G "$@" 2>&1 | tail -2
perf report -i $W/perf2.data --comm buster-wf-graft$1 --stdio --no-children --sort dso,symbol 2>/dev/null | grep -v "^#" | grep -v "^$" | head -90
