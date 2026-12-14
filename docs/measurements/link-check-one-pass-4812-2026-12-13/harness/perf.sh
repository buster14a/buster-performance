#!/bin/bash
# buster#4812: perf record of link_check's repeats (harness) on the full pipeline's -c of sqlite3.c, one arm per lock hold.
export EXCLUSIVE_OWNER=claude-4812 EXCLUSIVE_TITLE="GitHub issue #4812" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4812
D="$HOME/buster-fast-bench/4812-claude"
SQL="$HOME/buster-fast-bench/wf-corpus/sqlite/sqlite3.c"
W="${W:-notape}"
for t in ${ARMS:-base fix}; do
  case "$W" in
    asm) args=(assemble -o "/dev/shm/4812-$t-asm.o" "$D/sqlite3-gcc-O2.s") ;;
    notape) args=(--no-tape -c -o "/dev/shm/4812-$t-notape.o" "$SQL") ;;
  esac
  BUSTER_LINK_CHECK_REPEAT=300 timeout -k 5 300 "$HOME/buster-fast-bench/exclusive.sh" perf record -q -e cycles:u -o "$D/perf-$W-$t.data" taskset -c 2 "$D/$t/build/compiler" "${args[@]}" > "$D/perf-$W-$t.log" 2>&1
  perf report -i "$D/perf-$W-$t.data" --no-children --sort symbol --stdio > "$D/perf-$W-$t.report" 2>/dev/null
  head -30 "$D/perf-$W-$t.report" | grep -v "^#" | grep -v "^$" | head -12
done
