#!/bin/bash
# One lock hold per step; each step's status is saved before anything else runs.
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
step build ./build.sh || exit 1
grep -q "build exit 0" out/build.log || exit 1
for b in bin/b2_*; do "$b" --self-test > /dev/null 2>&1 || { echo "self-test failed for $b" >> queue.log; exit 1; }; done
step verify ./verify.sh || exit 1
step wl_sqlite3_steady python3 run_wl.py --bdir "$D/bin" --wl sqlite3_steady --wfir inputs/sqlite3.wfir --iters 10 --rounds 5 --out-csv out/sqlite3_steady.csv
step wl_sqlite3_cold1 python3 run_wl.py --bdir "$D/bin" --wl sqlite3_cold1 --wfir inputs/sqlite3.wfir --iters 1 --rounds 11 --out-csv out/sqlite3_cold1.csv
step wl_sqlite3_vdbe python3 run_wl.py --bdir "$D/bin" --wl sqlite3_vdbe --wfir inputs/sqlite3.wfir --iters 150 --rounds 5 --only-fn sqlite3VdbeExec --out-csv out/sqlite3_vdbe.csv
step wl_luaV_execute python3 run_wl.py --bdir "$D/bin" --wl luaV_execute --wfir inputs/lvm.wfir --iters 150 --rounds 5 --only-fn luaV_execute --out-csv out/luaV_execute.csv
step wl_lvm_steady python3 run_wl.py --bdir "$D/bin" --wl lvm_steady --wfir inputs/lvm.wfir --iters 100 --rounds 5 --out-csv out/lvm_steady.csv
step wl_raddbg_steady python3 run_wl.py --bdir "$D/bin" --wl raddbg_steady --wfir inputs/raddbg.wfir --iters 5 --rounds 5 --out-csv out/raddbg_steady.csv
echo "$(date -u +%FT%TZ) queue done" >> "$D/queue.log"
