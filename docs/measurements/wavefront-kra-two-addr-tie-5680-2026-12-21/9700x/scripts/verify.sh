#!/bin/bash
# Certificate check and quality metrics for both arms on the three corpora, plus WFMOP1 hashes.
set -u
D=$(cd "$(dirname "$0")" && pwd)
rc=0
for arm in base head; do
  for f in sqlite3 lvm raddbg; do
    taskset -c 2 "$D/bin/b2_${arm}_p0" --dump "$D/inputs/$f.wfir" --verify --dump-mop "$D/out/${arm}_$f.wfmop" > "$D/out/verify_${arm}_$f.log" 2>&1 || rc=1
    echo "$arm $f exit=$? $(grep -E '^\[VERIFY' "$D/out/verify_${arm}_$f.log" | sed 's/ time=.*//')"
  done
  for fn in luaV_execute; do
    taskset -c 2 "$D/bin/b2_${arm}_p0" --dump "$D/inputs/lvm.wfir" --verify --only-fn $fn 2>&1 | sed 's/ time=.*//' | sed "s/^/$arm $fn /"
  done
  for fn in sqlite3VdbeExec yy_reduce; do
    taskset -c 2 "$D/bin/b2_${arm}_p0" --dump "$D/inputs/sqlite3.wfir" --verify --only-fn $fn 2>&1 | sed 's/ time=.*//' | sed "s/^/$arm $fn /"
  done
  taskset -c 2 "$D/bin/b2_${arm}_p0" --self-test 2>&1 | tail -1 | sed "s/^/$arm /"
done
sha256sum "$D"/out/*.wfmop
echo "verify exit $rc"
