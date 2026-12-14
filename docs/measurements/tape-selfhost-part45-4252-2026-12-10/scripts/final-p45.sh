#!/bin/bash
# final-p45.sh: the parts 4+5 PR's checks at the branch's head (after chain2): Develop build, test-tape --cross-check, CI's
# five tape rows; Release's call graph check; ASan and MSan Release builds and the rows by each; a partial stage 2.
set -u
L=/home/user/buster/build/selfhost-4252
cd /home/user/buster || exit 1
until grep -q 'chain2 done' $L/chain2-p45.out; do sleep 20; done
echo "head $(git rev-parse HEAD) $(git status --short | grep -v '^??' | wc -l) changed files"
./build.sh > $L/final-develop-build.log 2>&1; echo "develop build=$? $(date -u +%T)"
cp --reflink=never build/compiler $L/final-develop
$L/final-develop test-tape --cross-check > $L/final-test-tape.log 2>&1; echo "test-tape --cross-check=$? $(date -u +%T)"
$L/rows.sh $L/final-develop $L/rows-final-develop.out; echo "develop rows done $(date -u +%T)"
./build.sh check-call-graph --config Release > $L/final-call-graph.log 2>&1; echo "call graph=$? $(date -u +%T)"
for san in address memory; do
    (BUSTER_SANITIZER=$san ./build.sh --config Release > $L/final-$san-build.log 2>&1); echo "$san build=$? $(date -u +%T)"
    $L/rows.sh build/cmake/native-$san-O3/Release/compiler $L/rows-final-$san.out; echo "$san rows done $(date -u +%T)"
done
./build.sh > /dev/null 2>&1
rm -rf $L/stage2-final; $L/stage2.sh $L/final-develop $L/stage2-final > /dev/null 2>&1; cat $L/stage2-final/status.txt
echo final done
