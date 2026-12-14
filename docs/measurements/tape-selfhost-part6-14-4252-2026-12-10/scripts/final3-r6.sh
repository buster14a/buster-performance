#!/bin/bash
# final3-r6.sh: the PR head's checks after main's merge (8856af9c3): Develop build, test-tape --cross-check, CI's five tape rows;
# ASan and MSan Release builds and their rows; Release build and the call graph check.
set -u
P=/home/user/buster/build/p14
cd /home/user/buster/build/wt-r6 || exit 1
echo "head $(git rev-parse HEAD) $(git status --short | grep -v '^??' | wc -l) changed files"
./build.sh > $P/final3-develop-build.log 2>&1; echo "develop build=$? $(date -u +%T)"
cp --reflink=never build/compiler $P/final3-develop
$P/final3-develop test-tape --cross-check > $P/final3-test-tape.log 2>&1; echo "test-tape --cross-check=$? $(date -u +%T)"
$P/rows-r6.sh $P/final3-develop $P/rows-final3-develop.out; echo "develop rows done $(date -u +%T)"
/home/user/buster-performance/docs/measurements/tape-selfhost-part45-4252-2026-12-10/scripts/zen5-build.sh /home/user/buster/build/wt-r6 > $P/final3-zen5-build.log 2>&1; echo "zen5 build=$? $(date -u +%T)"
cp --reflink=never build/cmake/znver5-g0/Release/compiler $P/g2/head3; sha256sum $P/g2/head3
for san in address memory; do
    (BUSTER_SANITIZER=$san ./build.sh --config Release > $P/final3-$san-build.log 2>&1); echo "$san build=$? $(date -u +%T)"
    $P/rows-r6.sh build/cmake/native-$san-O3/Release/compiler $P/rows-final3-$san.out; echo "$san rows done $(date -u +%T)"
done
./build.sh --config Release > $P/final3-release-build.log 2>&1; echo "release build=$? $(date -u +%T)"
./build.sh check-call-graph --config Release > $P/final3-call-graph.log 2>&1; echo "call graph=$? $(date -u +%T)"
L=/home/user/buster/build/selfhost-4252
rm -rf $P/stage2-final3; $P/stage2-r6.sh $P/final3-develop $P/stage2-final3 > /dev/null 2>&1; cat $P/stage2-final3/status.txt
rm -rf $P/census3-w $P/census3-loud
CENSUS_EPOCH=1792454400 JOBS=4 $L/census.sh $P/final3-develop $P/census3-w -w > /dev/null 2>&1; echo "census -w: tape $(awk -F'\t' '$3>0' $P/census3-w/status.tsv | wc -l) of $(wc -l < $P/census3-w/status.tsv)"
CENSUS_EPOCH=1792454400 JOBS=4 $L/census.sh $P/final3-develop $P/census3-loud > /dev/null 2>&1; echo "census: tape $(awk -F'\t' '$3>0' $P/census3-loud/status.tsv | wc -l) of $(wc -l < $P/census3-loud/status.tsv)"
./build.sh > /dev/null 2>&1
echo final3 done
