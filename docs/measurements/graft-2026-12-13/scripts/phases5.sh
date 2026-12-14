#!/bin/bash
# buster#4991: the bench's small edit of sqlite3.c (a statement that adds code), stat trusted, through the client and
# server: the server's phases, the client's wall time, and where the server's and client's samples fall.
R=~/buster-fast-bench/4991-claude; BIN=$R/bin; W=/dev/shm/graft-4991
G=$BIN/buster-wf-graft-client
export BUSTER_GRAFT_SERVER_IDLE_MS=3000
D=$W/ph5; rm -rf $D; mkdir -p $D/cache; cp ~/buster-fast-bench/wf-corpus/sqlite/sqlite3.c ~/buster-fast-bench/wf-corpus/sqlite/sqlite3.h ~/buster-fast-bench/wf-corpus/sqlite/sqlite3ext.h $D/
cd $D; sleep 0.05
cat > loop.py <<'PY'
import subprocess, sys, time
g = sys.argv[1]; n = int(sys.argv[2]); show = sys.argv[3] == "1"
src = open('sqlite3.c', 'rb').read()
anchor = b"\n  if( z==0 ) return 0;"
at = src.index(anchor) + len(anchor)
cmd = ["taskset", "-c", "2", g, "--graft-dir", "cache", "--graft-stats", "--graft-trust-stat", "-c", "-w", "sqlite3.c", "-o", "g.o"]
subprocess.run(cmd, check=True, stderr=subprocess.DEVNULL)
subprocess.run(["taskset", "-c", "2", g, "--graft-dir", "cache", "--graft-sync"], check=True)
walls = []
for i in range(n):
    open('sqlite3.c', 'wb').write(src[:at] + b" { volatile int graft_bench_v = %d; (void)graft_bench_v; }" % (i + 1) + src[at:])
    time.sleep(0.02)
    t0 = time.perf_counter_ns()
    r = subprocess.run(cmd, check=True, stderr=subprocess.PIPE)
    walls.append((time.perf_counter_ns() - t0) / 1e3)
    if show and i >= 3 and i < 11: sys.stdout.write(r.stderr.decode()[:175] + "\n")
walls.sort()
print("wall us (python subprocess, includes taskset): median %.0f min %.0f" % (walls[len(walls) // 2], walls[0]))
PY
python3 loop.py $G 14 1
perf record -q -F 30000 -a -C 2 -o $W/perf5.data -- python3 loop.py $G 300 0 2>&1 | tail -1
echo "== by command"
perf report -i $W/perf5.data --stdio --no-children --sort comm 2>/dev/null | grep -v "^#" | grep -v "^$" | head -8
echo "== server: user vs kernel"
perf report -i $W/perf5.data --comm buster-wf-graft --stdio --no-children --sort dso 2>/dev/null | grep -v "^#" | grep -v "^$" | head -5
echo "== server: top symbols"
perf report -i $W/perf5.data --comm buster-wf-graft --stdio --no-children --sort symbol 2>/dev/null | grep -v "^#" | grep -v "^$" | head -40
pkill -f "buster-wf-graft --graft-serve /dev/shm/graft-4991" 2>/dev/null
