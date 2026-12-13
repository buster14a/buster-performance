#!/bin/bash
# buster#4812: perf stat of the harness's link_check repeats: each arm at REPEAT 0 and REPEAT 100 (15 rounds each), so
# the difference over 1,500 calls is link_check's per call. One run per lock hold, pinned to CPU 2.
export EXCLUSIVE_OWNER=claude-4812 EXCLUSIVE_TITLE="GitHub issue #4812" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4812
D="$HOME/buster-fast-bench/4812-claude"
SQL="$HOME/buster-fast-bench/wf-corpus/sqlite/sqlite3.c"
W="${W:-notape}"
OUT="$D/stat-$W.log"
: > "$OUT"
for t in ${ARMS:-base fix}; do
  case "$W" in
    asm) args=(assemble -o "/dev/shm/4812-$t-asm.o" "$D/sqlite3-gcc-O2.s") ;;
    notape) args=(--no-tape -c -o "/dev/shm/4812-$t-notape.o" "$SQL") ;;
  esac
  for r in 0 100; do
    BUSTER_LINK_CHECK_REPEAT=$r timeout -k 5 300 "$HOME/buster-fast-bench/exclusive.sh" perf stat -x, -e cycles:u,instructions:u,branches:u,branch-misses:u taskset -c 2 "$D/$t/build/compiler" "${args[@]}" 2>&1 >/dev/null | grep -a "cycles\|instructions\|branch" | sed "s/^/$t r$r /" >> "$OUT"
  done
done
echo done >> "$OUT"
