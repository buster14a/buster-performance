#!/bin/bash
# final-r6.sh: parts 6 to 14's checks at wt-r6's head (on main 2d6aa2acc): Develop build, test-tape --cross-check, CI's
# five tape rows; Release's call graph check; ASan and MSan Release builds and the rows by each; a partial stage 2; the
# census with -w and without; the zen5 Release head for G2.
set -u
P=/home/user/buster/build/p14; L=/home/user/buster/build/selfhost-4252
cd /home/user/buster/build/wt-r6 || exit 1
until grep -q 'faults14b done' $P/faults14b.out; do sleep 20; done
echo "head $(git rev-parse HEAD) $(git status --short | grep -v '^??' | wc -l) changed files"
./build.sh > $P/final-develop-build.log 2>&1; echo "develop build=$? $(date -u +%T)"
cp --reflink=never build/compiler $P/final-develop
$P/final-develop test-tape --cross-check > $P/final-test-tape.log 2>&1; echo "test-tape --cross-check=$? $(date -u +%T)"
$P/rows-r6.sh $P/final-develop $P/rows-final-develop.out; echo "develop rows done $(date -u +%T)"
./build.sh check-call-graph --config Release > $P/final-call-graph.log 2>&1; echo "call graph=$? $(date -u +%T)"
for san in address memory; do
    (BUSTER_SANITIZER=$san ./build.sh --config Release > $P/final-$san-build.log 2>&1); echo "$san build=$? $(date -u +%T)"
    $P/rows-r6.sh build/cmake/native-$san-O3/Release/compiler $P/rows-final-$san.out; echo "$san rows done $(date -u +%T)"
done
rm -rf $P/stage2-final; $P/stage2-r6.sh $P/final-develop $P/stage2-final > /dev/null 2>&1; cat $P/stage2-final/status.txt
rm -rf $P/census-w $P/census-loud
CENSUS_EPOCH=1792454400 JOBS=4 $L/census.sh $P/final-develop $P/census-w -w > /dev/null 2>&1; echo "census -w: tape $(awk -F'\t' '$3>0' $P/census-w/status.tsv | wc -l) of $(wc -l < $P/census-w/status.tsv)"
CENSUS_EPOCH=1792454400 JOBS=4 $L/census.sh $P/final-develop $P/census-loud > /dev/null 2>&1; echo "census: tape $(awk -F'\t' '$3>0' $P/census-loud/status.tsv | wc -l) of $(wc -l < $P/census-loud/status.tsv)"
/home/user/buster-performance/docs/measurements/tape-selfhost-part45-4252-2026-12-10/scripts/zen5-build.sh /home/user/buster/build/wt-r6 > $P/final-zen5-build.log 2>&1; echo "zen5 build=$? $(date -u +%T)"
cp --reflink=never build/compiler $P/g2/head; sha256sum $P/g2/base $P/g2/head
./build.sh > /dev/null 2>&1
echo final done
