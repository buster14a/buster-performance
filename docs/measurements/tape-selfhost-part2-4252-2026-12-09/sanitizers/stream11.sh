#!/bin/bash
# stream11.sh: CI's test-tape-stream rows (correctness.tests 287-299) with build/wt-head's ASan and MSan Release builds.
cd /home/user/buster/build/wt-head || exit 1
C=/home/user/buster/build/corpus
corpus=(--predefines "$C/provenance/gnu17-pinned-predefines.txt" --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc
    -isystem "$C/headers/usr/lib/clang/23/include" -isystem "$C/headers/usr/local/include" -isystem "$C/headers/usr/include")
ctest=$(sed -n 's|^\([0-9][0-9]*\)$|/home/user/buster/build/c-testsuite/tests/single-exec/\1.c|p' tests/c-testsuite/subset.txt)
for s in address memory; do
    bin=build/cmake/native-$s-O3/Release/compiler
    n=0
    for opts in "--expect-taken 951" "-fPIC --expect-taken 951" "-fpic --expect-taken 951" "-fPIE --expect-taken 951" "-mavx2 --expect-taken 951" "-std=c23 --expect-taken 951" "--fault 0" "--fault 1" "--fault 2"; do
        n=$((n+1))
        $bin test-tape-stream -w $opts tests/tape-stream/*.c > /home/user/buster/build/g2-4252/stream-$s-$n.log 2>&1
        echo "$s row $n ($opts) exit $? reports $(grep -ciE 'ERROR: (Address|Memory)Sanitizer|runtime error|WARNING: MemorySanitizer' /home/user/buster/build/g2-4252/stream-$s-$n.log): $(tail -1 /home/user/buster/build/g2-4252/stream-$s-$n.log | cut -c1-150)"
    done
    $bin test-tape-stream -w --expect-taken 125 "${corpus[@]}" $ctest > /home/user/buster/build/g2-4252/stream-$s-ctest.log 2>&1
    echo "$s ctest exit $? reports $(grep -ciE 'ERROR: (Address|Memory)Sanitizer|runtime error|WARNING: MemorySanitizer' /home/user/buster/build/g2-4252/stream-$s-ctest.log): $(tail -1 /home/user/buster/build/g2-4252/stream-$s-ctest.log | cut -c1-150)"
done
