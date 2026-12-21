#!/bin/bash
D=$(cd "$(dirname "$0")" && pwd)
export EXCLUSIVE_OWNER=claude-5680 EXCLUSIVE_TITLE="GitHub issue #5680 (K-RA two-address tie)" EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5680"
X=$HOME/buster-fast-bench/exclusive.sh
cd "$D"
step() {
  local name=$1; shift
  echo "$(date -u +%FT%TZ) start $name" >> "$D/queue.log"
  timeout 900 "$X" "$@" > "$D/out/$name.log" 2>&1
  local st=$?
  echo "$(date -u +%FT%TZ) end $name status=$st" >> "$D/queue.log"
  return $st
}
step build_lean ./build_lean.sh || exit 1
grep -q "build exit 0" out/build_lean.log || exit 1
step wl2_sqlite3_steady python3 run_wl.py --bdir "$D/bin" --arms base,head,lean --wl sqlite3_steady --wfir inputs/sqlite3.wfir --iters 10 --rounds 5 --out-csv out/sqlite3_steady2.csv
step wl2_sqlite3_vdbe python3 run_wl.py --bdir "$D/bin" --arms base,head,lean --wl sqlite3_vdbe --wfir inputs/sqlite3.wfir --iters 150 --rounds 5 --only-fn sqlite3VdbeExec --out-csv out/sqlite3_vdbe2.csv
echo "$(date -u +%FT%TZ) queue2 done" >> "$D/queue.log"
