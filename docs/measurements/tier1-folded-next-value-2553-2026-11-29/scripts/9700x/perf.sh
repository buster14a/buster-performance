#!/usr/bin/env bash
# perf.sh: cycles:u profiles of speedtest1 at shift 0, base and head, three runs each in turn (period 100003, below
# the 9700X's 63,300 samples a second), on CPU 2; then each function's cycles from perf report. One hold.
set -u
. $(dirname $0)/common.sh
mkdir -p $W/perf && cd $W/perf || exit 1
cat > inner.sh <<P
#!/usr/bin/env bash
for k in 1 2 3; do
  for t in base head; do
    d=\$(mktemp -d /dev/shm/st2553p.XXXXXX) && mkdir \$d/db \$d/tmp
    (cd \$d/db && SQLITE_TMPDIR=\$d/tmp taskset -c 2 perf record -q -e cycles:u -c 100003 -o $W/perf/\$t-\$k.data $W/exe/st-\$t-s0 $STOPTS speedtest1.db > /dev/null 2>&1)
    rm -rf \$d
  done
done
P
chmod +x inner.sh
$L timeout -k 5 600 ./inner.sh
for t in base head; do for k in 1 2 3; do perf report -q -i $t-$k.data --sort symbol --stdio 2>/dev/null | awk 'NF>=3 {print $1, $NF}' > $t-$k.txt; done; done
log "perf done"
