#!/bin/bash
# c074main.sh REV: the nightly's c074 (measure-tier1-rows --runs 11 --march znver5 --lexer c_lexer.c, as 9700x.yml runs it
# on a dispatched run, without a base) by /tmp/claude-2029b/compiler-REV from the tree's src at REV, in one lock hold with
# the step's 6-minute limit.
set -u
rev=$1
base=/tmp/claude-2029b
cd "$base/tree-$rev" || exit 1
export EXCLUSIVE_OWNER=claude-2029b EXCLUSIVE_TITLE="CI redesign and nightly snapshot pairing: c074 at main before the pin" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2029
unset SOURCE_DATE_EPOCH CPATH C_INCLUDE_PATH BUSTER_TEST_TAPE_BAILS BUSTER_TAPE BUSTER_NO_TAPE
out="$base/c074-$rev"
rm -rf "$out"; mkdir -p "$out"
~/buster-fast-bench/exclusive.sh timeout -k 5 360 bash -c '
    out=$1; compiler=$2
    clang --version | head -1
    cat /proc/loadavg
    start=$(date +%s)
    taskset -c 2 "$compiler" measure-tier1-rows --runs 11 --clang clang --march znver5 --lexer src/buster/compiler/c_lexer.c --directory "$out"
    echo "measure-status $? after $(( $(date +%s) - start )) s"
    cat /proc/loadavg' c074 "$out" "$base/compiler-$rev" > "$base/c074-$rev.log" 2>&1
rm -rf "$out"
echo finished >> "$base/c074-$rev.log"
