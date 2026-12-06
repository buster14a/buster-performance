#!/bin/sh
# Builds the base and fixed trees as Release, znver5, each under its own hold of the 9700X lock.
dir=$HOME/buster-fast-bench/4218-claude
export EXCLUSIVE_OWNER=claude-4218
export EXCLUSIVE_TITLE="tape: linear initializer override checks (#4203, #4218): Release builds"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4218
for tree in base fix; do
    cd "$dir/$tree" || exit 1
    echo "== $tree $(date -u +%FT%TZ)"
    ~/buster-fast-bench/exclusive.sh timeout -k 10 900 env BUSTER_HOST_ARCH=znver5 ./build.sh --config Release 2>&1 | tail -4
    ls -la build/compiler
done
echo "done $(date -u +%FT%TZ)"
