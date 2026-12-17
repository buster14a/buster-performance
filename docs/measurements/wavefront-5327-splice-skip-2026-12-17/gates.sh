#!/bin/bash
# Runs wf_gates gate by gate (each under the 9700X lock) for the base and the branch, keeping each run's objects.
set -u
D=$HOME/buster-fast-bench/5327-claude
BASE=$1
cd "$D"
[ -d base ] || git -C buster worktree add -q --detach ../base "$BASE"
export EXCLUSIVE_OWNER=claude-5327 EXCLUSIVE_TITLE="Wavefront #5327: skipped-group directives at logical line starts (#5293)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5327
for v in new; do
    repo=$D/buster; [ "$v" = base ] && repo=$D/base
    rm -rf "$D/tmp-$v"; mkdir -p "$D/tmp-$v"
    (cd "$repo" && mkdir -p build && clang -O2 -Wall -Wextra -Werror tools/wavefront/wf_gates.c -o build/wf_gates)
    for g in build self tile ctest sqlite lua musl rad san; do
        (cd "$repo" && ~/buster-fast-bench/exclusive.sh timeout -k 5 900 ./build/wf_gates --only $g --tmp "$D/tmp-$v" --keep-tmp --ctest $HOME/buster-fast-bench/wf-ceiling-agy/corpora/ctest/tests/single-exec --lua $HOME/buster-fast-bench/wf-ceiling-agy/corpora/lua/lua-5.4.8/src --rad /dev/shm/graft-4991/rad/raddebugger-tape-5b0d5f6) >> "$D/gates-$v.log" 2>&1
        echo "$v $g exit $?" >> "$D/gates-summary.txt"
    done
done
echo DONE >> "$D/gates-summary.txt"
