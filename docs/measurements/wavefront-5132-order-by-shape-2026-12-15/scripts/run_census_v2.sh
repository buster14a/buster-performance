#!/usr/bin/env bash
set -euo pipefail

ROOT="$HOME/buster-fast-bench/5132-agy"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
S="$ROOT/src"
B="$ROOT/bin"
OUT="$ROOT/out2"
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
RAD="$HOME/buster-fast-bench/4961-neon/corpora/rad/raddebugger/build"

lock_run() {
  local title="$1"; shift
  EXCLUSIVE_OWNER=5132-agy \
  EXCLUSIVE_TITLE="$title" \
  EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5132" \
    ~/buster-fast-bench/exclusive.sh timeout -k 5 120 "$@"
}

mkdir -p "$OUT"/{strict,slots,l1_oc,synth}

# 1. Rebuild buster-wf-sort
lock_run "5132 rebuild sort-census v2" \
  "$CLANG" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
    -DBUSTER_WF_SORT_CENSUS=1 -D_exit=exit -I"$S/src" "$S/tools/wavefront/wf_driver.c" \
    -o "$B/buster-wf-sort" -lm

# 2. Strict (original #5132 eligibility) + w (within-fn) on sqlite/shell/raddbg
lock_run "5132 strict + within-fn (sqlite/shell/raddbg)" bash -c '
  set -euo pipefail
  D="'"$OUT"'/strict"
  { date -u; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; } > "$D/before.txt"
  for rep in 1 2 3 4 5; do
    for ps in o h s c l r w b; do
      WF_SU_ALLOW_SLOTS=0 WF_SU_CTR_GROUP=0 WF_SU_PASSES="$ps" taskset -c 2 "'"$B"'/buster-wf-sort" -c -w -I"'"$C"'" "'"$C"'/sqlite3.c" -o /dev/shm/wf5132_sk.o > "$D/sqlite_${ps}_${rep}.txt" 2>&1
    done
  done
  for rep in 1 2 3; do
    for ps in o h s c l r w b; do
      WF_SU_ALLOW_SLOTS=0 WF_SU_CTR_GROUP=0 WF_SU_PASSES="$ps" taskset -c 2 "'"$B"'/buster-wf-sort" -c -w -I"'"$C"'" "'"$C"'/shell.c" -o /dev/shm/wf5132_sk.o > "$D/shell_${ps}_${rep}.txt" 2>&1
    done
  done
  (
    cd "'"$RAD"'"
    RAD_FLAGS=(-c -w -O0 -g -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 "-DBUILD_GIT_HASH=\"5b0d5f6\"" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)
    for rep in 1 2 3; do
      for ps in o h s c l r w b; do
        WF_SU_ALLOW_SLOTS=0 WF_SU_CTR_GROUP=0 WF_SU_PASSES="$ps" taskset -c 2 "'"$B"'/buster-wf-sort" "${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o /dev/shm/wf5132_sk.o > "$D/raddbg_${ps}_${rep}.txt" 2>&1
      done
    done
  )
  rm -f /dev/shm/wf5132_sk.o
  { date -u; cat /proc/loadavg; } > "$D/after.txt"
'

# 3. Upper-bound ALLOW_SLOTS=1 on sqlite/shell/raddbg
lock_run "5132 allow-slots upper-bound (sqlite/shell/raddbg)" bash -c '
  set -euo pipefail
  D="'"$OUT"'/slots"
  { date -u; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; } > "$D/before.txt"
  for rep in 1 2 3 4 5; do
    for ps in o h c r w b; do
      WF_SU_ALLOW_SLOTS=1 WF_SU_CTR_GROUP=0 WF_SU_PASSES="$ps" taskset -c 2 "'"$B"'/buster-wf-sort" -c -w -I"'"$C"'" "'"$C"'/sqlite3.c" -o /dev/shm/wf5132_sk.o > "$D/sqlite_${ps}_${rep}.txt" 2>&1
    done
  done
  for rep in 1 2 3; do
    for ps in o h c r w b; do
      WF_SU_ALLOW_SLOTS=1 WF_SU_CTR_GROUP=0 WF_SU_PASSES="$ps" taskset -c 2 "'"$B"'/buster-wf-sort" -c -w -I"'"$C"'" "'"$C"'/shell.c" -o /dev/shm/wf5132_sk.o > "$D/shell_${ps}_${rep}.txt" 2>&1
    done
  done
  (
    cd "'"$RAD"'"
    RAD_FLAGS=(-c -w -O0 -g -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 "-DBUILD_GIT_HASH=\"5b0d5f6\"" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)
    for rep in 1 2 3; do
      for ps in o h c r w b; do
        WF_SU_ALLOW_SLOTS=1 WF_SU_CTR_GROUP=0 WF_SU_PASSES="$ps" taskset -c 2 "'"$B"'/buster-wf-sort" "${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o /dev/shm/wf5132_sk.o > "$D/raddbg_${ps}_${rep}.txt" 2>&1
      done
    done
  )
  rm -f /dev/shm/wf5132_sk.o
  { date -u; cat /proc/loadavg; } > "$D/after.txt"
'

# 4. L1 caches (group 1) and Zen 5 OC/FE_NOOP (group 2) on sqlite and raddbg (strict, o vs c vs r vs w)
lock_run "5132 L1 and Zen5 OC counters (sqlite/raddbg)" bash -c '
  set -euo pipefail
  D="'"$OUT"'/l1_oc"
  { date -u; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; } > "$D/before.txt"
  for grp in 1 2; do
    for rep in 1 2 3; do
      for ps in o c r w; do
        WF_SU_ALLOW_SLOTS=0 WF_SU_CTR_GROUP="$grp" WF_SU_PASSES="$ps" taskset -c 2 "'"$B"'/buster-wf-sort" -c -w -I"'"$C"'" "'"$C"'/sqlite3.c" -o /dev/shm/wf5132_sk.o > "$D/sqlite_g${grp}_${ps}_${rep}.txt" 2>&1
      done
    done
    (
      cd "'"$RAD"'"
      RAD_FLAGS=(-c -w -O0 -g -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 "-DBUILD_GIT_HASH=\"5b0d5f6\"" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)
      for rep in 1 2 3; do
        for ps in o c r w; do
          WF_SU_ALLOW_SLOTS=0 WF_SU_CTR_GROUP="$grp" WF_SU_PASSES="$ps" taskset -c 2 "'"$B"'/buster-wf-sort" "${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o /dev/shm/wf5132_sk.o > "$D/raddbg_g${grp}_${ps}_${rep}.txt" 2>&1
        done
      done
    )
  done
  rm -f /dev/shm/wf5132_sk.o
  { date -u; cat /proc/loadavg; } > "$D/after.txt"
'

# 5. Synthetic order benchmark on 0bd3759e (48,000 statements, 20 shapes, 3 orders)
python3 "$ROOT/synth_gen.py" 400 120 "$OUT/synth/syn"
lock_run "5132 synthetic 3-order benchmark on 0bd3759e" bash -c '
  set -euo pipefail
  D="'"$OUT"'/synth"
  { date -u; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; } > "$D/before.txt"
  for v in sorted grouped shuffled; do
    taskset -c 2 "'"$B"'/buster-wf-plain" --perf-stages 7 "$D/syn_${v}.c" /dev/shm/wf5132_syn.o -w > "$D/stages_${v}.txt" 2>&1
  done
  rm -f /dev/shm/wf5132_syn.o
  { date -u; cat /proc/loadavg; } > "$D/after.txt"
'

echo "DONE_V2"
