#!/usr/bin/env bash
# usage: ibsmisp.sh BIN OUT N PERIOD : IBS op samples (user, every PERIOD dispatched ops) over N compiles of sqlite3.c;
#   per sampled RIP: op samples, retired branch samples, taken, mispredicted (both directions, unlike branch records)
set -uo pipefail
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
S=$(mktemp -d /dev/shm/wfibs.XXXXXX)
trap 'rm -rf "$S"' EXIT
taskset -c 2 perf record -q -R -e ibs_op/cnt_ctl=1,swfilt=1/u -c "$4" -o "$S/p.data" -- bash -c "for i in \$(seq $3); do $1 -c -w -I$C/sqlite $C/sqlite/sqlite3.c -o $S/x.o; done" > "$S/rec.log" 2>&1
head -3 "$S/rec.log"
ls -la "$S/p.data"
perf report -D -i "$S/p.data" 2>/dev/null | grep -E '^(IbsOpRip|ibs_op_data):' | awk '
  /^IbsOpRip:/ { rip = $2; next }
  /^ibs_op_data:/ {
    if ($0 ~ /RipInvalid 1/) { bad++; next }
    ops[rip]++; n++
    if ($0 ~ /BrnRet 1/) { br[rip]++; nb++ }
    if ($0 ~ /OpBrnTaken 1/) tk[rip]++
    if ($0 ~ /OpBrnMisp 1/) { mp[rip]++; nm++ }
  }
  END {
    printf("# samples %d branch %d misp %d ripinvalid %d\n", n, nb, nm, bad)
    for (r in ops) printf("%s %d %d %d %d\n", r, ops[r], br[r] + 0, tk[r] + 0, mp[r] + 0)
  }' > "$2"
head -1 "$2"
