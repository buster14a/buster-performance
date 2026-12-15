#!/usr/bin/env bash
set -euo pipefail

ROOT="$HOME/buster-fast-bench/5132-agy"
BIN_PLAIN="$ROOT/bin/buster-wf-plain"
BIN_SORT="$ROOT/bin/buster-wf-sort"
OUT="$ROOT/out"
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
RAD="$HOME/buster-fast-bench/4961-neon/corpora/rad/raddebugger/build"

RAD_FLAGS=(
  -c -w -O0 -g -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES
  -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1
  '-DBUILD_GIT_HASH="5b0d5f6"'
  -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103
  -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16
  -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system
)

lock_run() {
  local title="$1"; shift
  EXCLUSIVE_OWNER=5132-agy \
  EXCLUSIVE_TITLE="$title" \
  EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5132" \
    ~/buster-fast-bench/exclusive.sh timeout -k 5 120 "$@"
}

mkdir -p "$OUT"/{sqlite,shell,raddbg}

# 1. Verify bit-identical .o across all three corpora
lock_run "5132 verify bit-identical .o" bash -c '
  set -euo pipefail
  C='"$C"'
  RAD='"$RAD"'
  BIN_PLAIN='"$BIN_PLAIN"'
  BIN_SORT='"$BIN_SORT"'
  OUT='"$OUT"'
  RAD_FLAGS=(-c -w -O0 -g -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 "-DBUILD_GIT_HASH=\"5b0d5f6\"" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)

  : > "$OUT/cmp.txt"
  "$BIN_PLAIN" -c -w -I"$C" "$C/sqlite3.c" -o /dev/shm/wf5132_p.o
  WF_SU_PASSES=c "$BIN_SORT" -c -w -I"$C" "$C/sqlite3.c" -o /dev/shm/wf5132_s.o >/dev/null 2>&1
  cmp -s /dev/shm/wf5132_p.o /dev/shm/wf5132_s.o && echo "sqlite3.o: IDENTICAL" >> "$OUT/cmp.txt" || { echo "sqlite3.o: DIFFERS" >> "$OUT/cmp.txt"; exit 1; }

  "$BIN_PLAIN" -c -w -I"$C" "$C/shell.c" -o /dev/shm/wf5132_p.o
  WF_SU_PASSES=c "$BIN_SORT" -c -w -I"$C" "$C/shell.c" -o /dev/shm/wf5132_s.o >/dev/null 2>&1
  cmp -s /dev/shm/wf5132_p.o /dev/shm/wf5132_s.o && echo "shell.o: IDENTICAL" >> "$OUT/cmp.txt" || { echo "shell.o: DIFFERS" >> "$OUT/cmp.txt"; exit 1; }

  (
    cd "$RAD"
    "$BIN_PLAIN" "${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o /dev/shm/wf5132_p.o
    WF_SU_PASSES=c "$BIN_SORT" "${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o /dev/shm/wf5132_s.o >/dev/null 2>&1
  )
  cmp -s /dev/shm/wf5132_p.o /dev/shm/wf5132_s.o && echo "raddbg_main.o: IDENTICAL" >> "$OUT/cmp.txt" || { echo "raddbg_main.o: DIFFERS" >> "$OUT/cmp.txt"; exit 1; }
  rm -f /dev/shm/wf5132_p.o /dev/shm/wf5132_s.o
  cat "$OUT/cmp.txt"
'

# 2. Baseline --perf-stages on sqlite3.c, shell.c, raddbg_main.c (separate lock holds)
lock_run "5132 perf-stages sqlite3" bash -c '
  { date -u; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; } > "'"$OUT"'/stages_sqlite_before.txt"
  taskset -c 2 "'"$BIN_PLAIN"'" --perf-stages 5 "'"$C"'/sqlite3.c" /dev/shm/wf5132_st.o -w -I"'"$C"'" > "'"$OUT"'/stages_sqlite_plain.txt" 2>&1
  rm -f /dev/shm/wf5132_st.o
  { date -u; cat /proc/loadavg; } > "'"$OUT"'/stages_sqlite_after.txt"
'

lock_run "5132 perf-stages shell" bash -c '
  { date -u; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; } > "'"$OUT"'/stages_shell_before.txt"
  taskset -c 2 "'"$BIN_PLAIN"'" --perf-stages 5 "'"$C"'/shell.c" /dev/shm/wf5132_st.o -w -I"'"$C"'" > "'"$OUT"'/stages_shell_plain.txt" 2>&1
  rm -f /dev/shm/wf5132_st.o
  { date -u; cat /proc/loadavg; } > "'"$OUT"'/stages_shell_after.txt"
'

lock_run "5132 perf-stages raddbg" bash -c '
  { date -u; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; } > "'"$OUT"'/stages_raddbg_before.txt"
  cd "'"$RAD"'"
  taskset -c 2 "'"$BIN_PLAIN"'" --perf-stages 3 ../src/raddbg/raddbg_main.c /dev/shm/wf5132_st.o -w -O0 -g -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 "-DBUILD_GIT_HASH=\"5b0d5f6\"" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system > "'"$OUT"'/stages_raddbg_plain.txt" 2>&1
  rm -f /dev/shm/wf5132_st.o
  { date -u; cat /proc/loadavg; } > "'"$OUT"'/stages_raddbg_after.txt"
'

# 3. Sorted-order census, one pass per process (separate lock holds per corpus)
lock_run "5132 sort-census sqlite (5 reps)" bash -c '
  D="'"$OUT"'/sqlite"
  { date -u; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; } > "$D/before.txt"
  for rep in 1 2 3 4 5; do
    for ps in o h s c l r b; do
      WF_SU_PASSES="$ps" taskset -c 2 "'"$BIN_SORT"'" -c -w -I"'"$C"'" "'"$C"'/sqlite3.c" -o /dev/shm/wf5132_sk.o > "$D/census_${ps}_${rep}.txt" 2>&1
    done
  done
  rm -f /dev/shm/wf5132_sk.o
  { date -u; cat /proc/loadavg; } > "$D/after.txt"
'

lock_run "5132 sort-census shell (3 reps)" bash -c '
  D="'"$OUT"'/shell"
  { date -u; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; } > "$D/before.txt"
  for rep in 1 2 3; do
    for ps in o h s c l r b; do
      WF_SU_PASSES="$ps" taskset -c 2 "'"$BIN_SORT"'" -c -w -I"'"$C"'" "'"$C"'/shell.c" -o /dev/shm/wf5132_sk.o > "$D/census_${ps}_${rep}.txt" 2>&1
    done
  done
  rm -f /dev/shm/wf5132_sk.o
  { date -u; cat /proc/loadavg; } > "$D/after.txt"
'

lock_run "5132 sort-census raddbg (3 reps)" bash -c '
  D="'"$OUT"'/raddbg"
  { date -u; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; } > "$D/before.txt"
  cd "'"$RAD"'"
  RAD_FLAGS=(-c -w -O0 -g -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 "-DBUILD_GIT_HASH=\"5b0d5f6\"" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)
  for rep in 1 2 3; do
    for ps in o h s c l r b; do
      WF_SU_PASSES="$ps" taskset -c 2 "'"$BIN_SORT"'" "${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o /dev/shm/wf5132_sk.o > "$D/census_${ps}_${rep}.txt" 2>&1
    done
  done
  rm -f /dev/shm/wf5132_sk.o
  { date -u; cat /proc/loadavg; } > "$D/after.txt"
'

# Record SHA-256 and toolchain metadata
{
  date -u
  uname -a
  "$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang" --version | head -n 2
  sha256sum "$BIN_PLAIN" "$BIN_SORT" "$C/sqlite3.c" "$C/shell.c" "$RAD/../src/raddbg/raddbg_main.c"
} > "$OUT/hashes-and-toolchain.txt"

echo "DONE"
