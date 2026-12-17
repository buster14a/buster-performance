#!/usr/bin/env bash
# #5310 follow-up: wf_gates on the revised head, main's gates for its objects, then compare. One grant per gate.
set -u
D=/home/david/buster-fast-bench/5328-claude/r2src
export EXCLUSIVE_OWNER=claude-5310 EXCLUSIVE_TITLE="Wavefront #5310: hot-loop-neutral head gates" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5310
B=$HOME/buster-fast-bench/wf-ceiling-agy/corpora
X=$HOME/buster-fast-bench/exclusive.sh
for t in head main; do
    args=(--tmp /dev/shm/5310-gates-$t --keep-tmp --ctest $B/ctest/tests/single-exec --lua $B/lua/lua-5.4.8/src --rad /dev/shm/graft-4991/rad/raddebugger-tape-5b0d5f6)
    cd $D/$t && clang -O2 -Wall -Wextra -Werror tools/wavefront/wf_gates.c -o $D/wf_gates_$t || exit 1
    rm -rf /dev/shm/5310-gates-$t
    gates="build self tile ctest sqlite lua musl rad san"
    [ $t = main ] && gates="build ctest sqlite lua musl rad"
    for g in $gates; do
        $X timeout -k 5 900 $D/wf_gates_$t "${args[@]}" --only $g
        echo "GATE-EXIT $t $g $?"
    done
done
cd /dev/shm/5310-gates-head
n=0; s=0
for o in $(find . -name '*.o' | grep -v 'tile_\|san_\|/wf_cc.o' | sort); do
    n=$((n + 1))
    if cmp -s "$o" "/dev/shm/5310-gates-main/$o"; then s=$((s + 1)); else echo "DIFFERS $o"; fi
done
echo "OBJECTS $s identical of $n"
rm -rf /dev/shm/5310-gates-head /dev/shm/5310-gates-main
echo ALL-DONE
