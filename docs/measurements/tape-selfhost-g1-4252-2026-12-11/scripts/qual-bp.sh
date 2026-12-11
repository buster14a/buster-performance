#!/bin/bash
# qual-bp.sh TREE: tools/ci/selfhost.c's qualification of TREE as drawn.yml's bootstrap row runs it, on this host
# (each step its own exclusive.sh hold).
set -u
T=$1
cd "$T" || exit 1
export BUSTER_HOST_ARCH=native BUSTER_DEBUG_INFO=0 BUSTER_SANITIZER=none BUSTER_FUZZ_AVAILABLE=0 BUSTER_FUZZ_ENTRY= BUSTER_BUILD_DEFINES=
X="env EXCLUSIVE_OWNER=claude-4252 EXCLUSIVE_TITLE=#4252-selfhost-qualification EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4252 $HOME/buster-fast-bench/exclusive.sh"
A=$T/qual
rm -rf $A && mkdir -p $A
./build.sh print-sources > $A/sources.argv && ./build.sh print-compile-flags --config Release > $A/flags.argv
$X ./build.sh --config Release > $A/build.log 2>&1; echo "build=$?"
compiler=$(./build.sh print-output --config Release)
clang -std=c17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing tools/ci/selfhost.c -o $A/qualify
$X "$A/qualify" "$compiler" "$A/sources.argv" "$A/flags.argv" "$A/result" 900 > $A/qualification.log 2>&1; echo "qualify=$?"
cat $A/result/PASS 2>/dev/null; echo
for o in $A/result/unit-*.o; do readelf -p .comment $o 2>/dev/null | grep -q 'buster tape' && echo tape || echo other; done | sort | uniq -c
grep 'selfhost: smoke' $A/qualification.log
