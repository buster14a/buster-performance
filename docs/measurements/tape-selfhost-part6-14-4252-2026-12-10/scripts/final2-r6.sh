#!/bin/bash
# final2-r6.sh: the PR head's checks after part 13's G2 fix: Develop build, test-tape --cross-check, CI's five tape rows;
# ASan and MSan Release builds and their rows; Release build and the call graph check.
set -u
P=/home/user/buster/build/p14
cd /home/user/buster/build/wt-r6 || exit 1
echo "head $(git rev-parse HEAD) $(git status --short | grep -v '^??' | wc -l) changed files"
./build.sh > $P/final2-develop-build.log 2>&1; echo "develop build=$? $(date -u +%T)"
cp --reflink=never build/compiler $P/final2-develop
$P/final2-develop test-tape --cross-check > $P/final2-test-tape.log 2>&1; echo "test-tape --cross-check=$? $(date -u +%T)"
$P/rows-r6.sh $P/final2-develop $P/rows-final2-develop.out; echo "develop rows done $(date -u +%T)"
for san in address memory; do
    (BUSTER_SANITIZER=$san ./build.sh --config Release > $P/final2-$san-build.log 2>&1); echo "$san build=$? $(date -u +%T)"
    $P/rows-r6.sh build/cmake/native-$san-O3/Release/compiler $P/rows-final2-$san.out; echo "$san rows done $(date -u +%T)"
done
./build.sh --config Release > $P/final2-release-build.log 2>&1; echo "release build=$? $(date -u +%T)"
./build.sh check-call-graph --config Release > $P/final2-call-graph.log 2>&1; echo "call graph=$? $(date -u +%T)"
./build.sh > /dev/null 2>&1
echo final2 done
