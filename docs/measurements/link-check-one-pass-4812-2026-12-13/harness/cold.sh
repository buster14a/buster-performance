#!/bin/bash
# buster#4812: the compile's own, single, cold link_check call (harness-apply-cold.py's counters), base and fix
# alternating, PAIRS pairs, each process its own lock hold, pinned to CPU 2. Usage: cold.sh WORKLOAD PAIRS
export EXCLUSIVE_OWNER=claude-4812 EXCLUSIVE_TITLE="GitHub issue #4812" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4812
D="$HOME/buster-fast-bench/4812-claude"
SQL="$HOME/buster-fast-bench/wf-corpus/sqlite/sqlite3.c"
W="$1"
P="$2"
OUT="$D/cold-$W.log"
: > "$OUT"
for p in $(seq 1 "$P"); do
  for t in ${ARMS:-base fix snap}; do
    case "$W" in
      asm) args=(assemble -o "/dev/shm/4812-$t-asm.o" "$D/sqlite3-gcc-O2.s") ;;
      notape) args=(--no-tape -c -o "/dev/shm/4812-$t-notape.o" "$SQL") ;;
    esac
    BUSTER_LINK_CHECK_COLD=1 timeout -k 5 300 "$HOME/buster-fast-bench/exclusive.sh" taskset -c 2 "$D/$t/build/compiler" "${args[@]}" 2>&1 | grep -a "link_check-cold" | sed "s/^/$t /" >> "$OUT"
  done
done
for t in ${ARMS:-base fix snap}; do sha256sum /dev/shm/4812-$t-$W.o >> "$OUT"; done
echo done >> "$OUT"
