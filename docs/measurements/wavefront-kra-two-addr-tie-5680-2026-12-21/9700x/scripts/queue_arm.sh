#!/bin/bash
# usage: queue_arm.sh ARM  (tree in ./ARM); builds it at three placements, checks WFMOP1 against head's, times base vs ARM
D=$(cd "$(dirname "$0")" && pwd)
ARM=$1
REF=${2:-head}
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
cat > "build_$ARM.sh" <<EOB
#!/bin/bash
set -eu
CC=\$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
for pad in 0 512 1024; do
  "\$CC" -std=c17 -O3 -march=znver5 -fno-strict-aliasing -DNDEBUG -DWF_PAD_BYTES=\$pad -c "$D/$ARM/tools/wavefront/wf_pad.c" -o "$D/bin/pad_\$pad.o"
  "\$CC" -std=c17 -O3 -march=znver5 -fno-strict-aliasing -DNDEBUG -Wall -Wextra -Werror -Wno-unused-function -I"$D/$ARM/src" -I"$D/$ARM/tools/wavefront" "$D/bin/pad_\$pad.o" "$D/$ARM/tools/wavefront/wf_opt_b2_test.c" -o "$D/bin/b2_${ARM}_p\$pad"
done
for f in sqlite3 lvm raddbg; do taskset -c 2 "$D/bin/b2_${ARM}_p0" --dump "$D/inputs/\$f.wfir" --verify --dump-mop "$D/out/${ARM}_\$f.wfmop" > /dev/null 2>&1 || { echo "verify \$f failed"; exit 1; }; { [ "$REF" = none ] || cmp "$D/out/${ARM}_\$f.wfmop" "$D/out/${REF}_\$f.wfmop" || { echo "wfmop \$f differs from $REF"; exit 1; }; }; done
echo "build exit 0"
EOB
chmod +x "build_$ARM.sh"
step "build_$ARM" "./build_$ARM.sh" || exit 1
grep -q "build exit 0" "out/build_$ARM.log" || exit 1
A="--arms base,$ARM"
step "wl_${ARM}_sqlite3_steady" python3 run_wl.py --bdir "$D/bin" $A --wl sqlite3_steady --wfir inputs/sqlite3.wfir --iters 10 --rounds 5 --out-csv "out/sqlite3_steady_$ARM.csv"
step "wl_${ARM}_sqlite3_cold1" python3 run_wl.py --bdir "$D/bin" $A --wl sqlite3_cold1 --wfir inputs/sqlite3.wfir --iters 1 --rounds 11 --out-csv "out/sqlite3_cold1_$ARM.csv"
step "wl_${ARM}_sqlite3_vdbe" python3 run_wl.py --bdir "$D/bin" $A --wl sqlite3_vdbe --wfir inputs/sqlite3.wfir --iters 150 --rounds 5 --only-fn sqlite3VdbeExec --out-csv "out/sqlite3_vdbe_$ARM.csv"
step "wl_${ARM}_luaV_execute" python3 run_wl.py --bdir "$D/bin" $A --wl luaV_execute --wfir inputs/lvm.wfir --iters 150 --rounds 5 --only-fn luaV_execute --out-csv "out/luaV_execute_$ARM.csv"
step "wl_${ARM}_lvm_steady" python3 run_wl.py --bdir "$D/bin" $A --wl lvm_steady --wfir inputs/lvm.wfir --iters 100 --rounds 5 --out-csv "out/lvm_steady_$ARM.csv"
step "wl_${ARM}_raddbg_steady" python3 run_wl.py --bdir "$D/bin" $A --wl raddbg_steady --wfir inputs/raddbg.wfir --iters 5 --rounds 5 --out-csv "out/raddbg_steady_$ARM.csv"
echo "$(date -u +%FT%TZ) queue $ARM done" >> "$D/queue.log"
