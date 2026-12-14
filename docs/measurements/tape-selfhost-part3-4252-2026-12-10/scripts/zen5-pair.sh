#!/bin/bash
# zen5-pair.sh: zen5 Release compilers of main 262314c11 and of the #4748 fix on it (9806ab043), in build/wt-main,
# for the 9700X (G2: main against p3b-final; the fix's cost: main against the fix; they don't run on this Xeon); then
# the fix commit alone checked with its native Develop build: test-tape and the differential on three directories
# (floor 0: main's path may not write a unit there; the "with --tape-pipe" line is the check).
set -u
L=/home/user/buster/build/selfhost-4252
W=/home/user/buster/build/wt-main
for c in 262314c11 9806ab043; do
    git -C "$W" checkout -q --detach "$c" || exit 1
    "$L/zen5-build.sh" "$W" > "$L/zen5-$c.log" 2>&1; echo "$c zen5 build=$? $(date -u +%T)"
    cp --reflink=never "$W/build/compiler" "$L/binp2/zen5-$c"
done
K=/home/user/buster/build/corpus
corpus=(--predefines "$K/provenance/gnu17-pinned-predefines.txt" --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc -isystem "$K/headers/usr/lib/clang/23/include" -isystem "$K/headers/usr/local/include" -isystem "$K/headers/usr/include")
cd "$W" && ./build.sh --jobs 4 > "$L/fix-alone-develop-build.log" 2>&1; echo "fix alone develop build=$?"
cp --reflink=never "$W/build/compiler" "$L/binp2/fix-9806ab043-develop"
./build/compiler test-tape > "$L/fix-alone-test-tape.log" 2>&1; echo "fix alone test-tape=$?"
for d in tests/tape/raw-nodebug tests/emission-metadata tests/driver; do
    ./build/compiler test-tape --differential --jobs 4 --tape-ceiling 0 --tape-floor 0 "$d" -- "${corpus[@]}" > "$L/fix-alone-diff-$(basename $d).log" 2>&1; echo "fix alone differential $d=$?"
done
echo pair done
