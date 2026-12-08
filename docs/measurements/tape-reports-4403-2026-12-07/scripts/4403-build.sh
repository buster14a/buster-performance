#!/bin/bash
# #4403: Release builds for znver5 of the branch's base and its head, one hold each.
set -euo pipefail
D=~/buster-fast-bench/3743-opencode-gbs
export EXCLUSIVE_OWNER=opencode-fable-4403 EXCLUSIVE_TITLE="tape reports -Wshift-op-parentheses (#4403)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4403
export BUSTER_HOST_ARCH=znver5
base=$1; head=$2
cd $D/buster
git fetch -q origin "$head" "$base" 2>/dev/null || git fetch -q origin
for pair in "base $base" "head $head"; do
    name=${pair%% *}; rev=${pair#* }
    tree=$D/4403-$name
    if [ ! -d $tree ]; then git worktree add -q --detach $tree $rev; else git -C $tree checkout -q --detach $rev; fi
    (cd $tree && ~/buster-fast-bench/exclusive.sh ./build.sh --config Release > $D/4403-$name.build.log 2>&1; tail -1 $D/4403-$name.build.log; git log --oneline -1; ls -la build/compiler; sha256sum build/compiler)
done
mkdir -p /dev/shm/opencode-gbs/o/{sqlite,rad,lua,musl,muslw}
echo BUILD-DONE
