#!/bin/bash
# buster#4812: link_check's time on main (base) and the change (fix), both Release builds with the same temporary
# harness (harness-apply.py: BUSTER_LINK_CHECK_REPEAT=N runs link_check N times in each of 15 rounds and prints the
# rounds' min/median/max ns per call). Arms alternate base/fix, PAIRS times, each run its own lock hold, pinned to CPU 2.
# Usage: measure.sh WORKLOAD REPEAT PAIRS   (WORKLOAD: asm | notape | testlink)
export EXCLUSIVE_OWNER=claude-4812 EXCLUSIVE_TITLE="GitHub issue #4812" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4812
D="$HOME/buster-fast-bench/4812-claude"
W="$1"
R="$2"
P="$3"
OUT="$D/measure-$W-r$R.log"
: > "$OUT"
SQL="$HOME/buster-fast-bench/wf-corpus/sqlite/sqlite3.c"
run()
{
  local t="$1"
  local c="$D/$t/build/compiler"
  case "$W" in
    asm) set -- "$c" assemble -o "/dev/shm/4812-$t-asm.o" "$D/sqlite3-gcc-O2.s" ;;
    notape) set -- "$c" --no-tape -c -o "/dev/shm/4812-$t-notape.o" "$SQL" ;;
    testlink) set -- "$c" test-link --functions 100000 ;;
  esac
  BUSTER_LINK_CHECK_REPEAT="$R" timeout -k 5 300 "$HOME/buster-fast-bench/exclusive.sh" taskset -c 2 "$@" 2>&1 | grep -a "link_check-harness\|error\|fail" | sed "s/^/$t /" >> "$OUT"
}
for p in $(seq 1 "$P"); do
  for t in ${ARMS:-base fix snap}; do
    run "$t"
  done
done
for t in ${ARMS:-base fix snap}; do
  for f in /dev/shm/4812-$t-$W.o; do [ -f "$f" ] && sha256sum "$f" >> "$OUT"; done
done
echo done >> "$OUT"
