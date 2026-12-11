#!/bin/bash
# c073main.sh REV: the nightly's c073 (measure-tier1-programs --check-code-size --tape --runs 11 --compiles 3, as
# 9700x.yml runs it on a dispatched run) by /tmp/claude-2029b/compiler-REV, --directory on /tmp as CI gives it, in one
# lock hold with the step's 5-minute limit. Inputs: the 2029-claude kit's speedtest1.c, Lua 5.4.8 and pinned scripts
# (read only).
set -u
rev=$1
base=/tmp/claude-2029b
kit=~/buster-fast-bench/2029-claude/programs
cd "$base" || exit 1
export EXCLUSIVE_OWNER=claude-2029b EXCLUSIVE_TITLE="CI redesign and nightly snapshot pairing: c073 at main before the pin" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2029
unset SOURCE_DATE_EPOCH CPATH C_INCLUDE_PATH BUSTER_TEST_TAPE_BAILS BUSTER_TAPE BUSTER_NO_TAPE
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
out="$base/c073-$rev"
rm -rf "$out"; mkdir -p "$out"
~/buster-fast-bench/exclusive.sh timeout -k 5 300 bash -c '
    sqlite=$1; inputs=$2; scripts=$3; out=$4; compiler=$5
    printf "%s  %s\n" 0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d "$sqlite/sqlite3.c" | sha256sum --check
    tcc="$(command -v tcc)"
    printf "%s  %s\n" 49e2d1afd09cdab6593ca127b056ccc35fc5f3a2d0e08dae67f604db2751c082 "$tcc" | sha256sum --check
    clang --version | head -1
    cat /proc/loadavg
    start=$(date +%s)
    taskset -c 2 "$compiler" measure-tier1-programs --check-code-size --tape --runs 11 --compiles 3 --clang clang --tcc "$tcc" --sqlite "$sqlite" --speedtest "$inputs" --lua "$inputs/lua-5.4.8/src" --scripts "$scripts" --directory "$out"
    echo "measure-status $? after $(( $(date +%s) - start )) s"
    cat /proc/loadavg' c073 "$sqlite" "$kit/inputs" "$kit/lua-scripts" "$out" "$base/compiler-$rev" > "$base/c073-$rev.log" 2>&1
cat "$out"/measure-tier1-programs-*/tape-left.txt > "$base/c073-$rev.tape-left.txt" 2> /dev/null
rm -rf "$out"
echo finished >> "$base/c073-$rev.log"
