#!/bin/bash
# checks17.sh DIR: the local checks of the committed head for the vector folds' change (#3445), the sanitizers first.
S=/tmp/claude-0/s/088835983725/scratchpad
D=$S/$1
cd $S/wt-3445 || exit 1
mkdir -p $D; : > $D/status
{ git rev-parse HEAD; git status --short | wc -l; } >> $D/status
C=/home/user/buster/build/c-testsuite
subset=$(sed -n "s|^\([0-9][0-9]*\)\$|$C/tests/single-exec/\1.c|p" tests/c-testsuite/subset.txt)
tests=("test-ir-optimize" "test-ir-gvn" "test-ir-licm" "test-ir-unroll" "test-ir-store-motion" "test-ir-vectorize" "test-ir-inline" "test-ir" "test-ir-simd" "test-ir-lowering" "test-ir-interpreter" "test-ir-metamorphic --seed 731 --count 6" "test-ir-source --simd -march=x86-64-v4 tests/ir/vector-i32.c tests/ir/mask-builtins.c tests/ir/bmi-builtins.c tests/ir/vector-rows.c tests/ir/carrier-rows.c" "test-ir-source --passes $subset" "test-tier1-masks" "test-tier1-wide" "test-tier1-pipeline --cross-check" "test-c-testsuite --cross-check --subset tests/c-testsuite/subset.txt $C")
run_tests() {
    k=0
    for t in "${tests[@]}"; do
        k=$((k + 1))
        n=$(echo "$t" | tr '\n' ' ' | cut -c1-60 | tr ' /' '__')
        timeout 2400 $2 $t > $D/$1-$k-$n.log 2>&1; code=$?; echo "$1 $(echo "$t" | tr '\n' ' ' | cut -c1-70) $code" >> $D/status
    done
    d=$(mktemp -d)
    printf 'double scale(double x) { double two = 2.0; double three = 3.0; return x * (two * three) + (two / 4.0); }\nint main(void) { return scale(1.0) == 6.5 ? 0 : 1; }\n' > $d/fold.c
    for passes in "" "--tier1-passes=+all"; do
        $2 --tier1 $passes -c $d/fold.c -o $d/fold.o && clang $d/fold.o -o $d/fold && $d/fold; echo "$1 tier1 $passes fold.c $?" >> $D/status
    done
}
for san in memory address; do
    BUSTER_SANITIZER=$san ./build.sh > $D/build-$san.log 2>&1; echo "build $san $?" >> $D/status
    compiler=$(BUSTER_SANITIZER=$san ./build.sh print-output)
    run_tests $san $compiler
done
BUSTER_HOST_ARCH=vector BUSTER_DEBUG_INFO=0 ./build.sh --config Release > $D/build-vector.log 2>&1; echo "build vector $?" >> $D/status
./build.sh --config Release > $D/build-release.log 2>&1; echo "build release $?" >> $D/status
./build/compiler test-ir-optimize > $D/release-test-ir-optimize.log 2>&1; echo "release test-ir-optimize $?" >> $D/status
./build.sh check-call-graph --config Release > $D/call-graph.log 2>&1; echo "call-graph $?" >> $D/status
./build.sh > $D/build-develop.log 2>&1; echo "build develop $?" >> $D/status
run_tests develop ./build/compiler
cc -O2 -o build/dco tools/dco/dco.c > $D/dco.log 2>&1 && build/dco audit --base origin/main --head HEAD >> $D/dco.log 2>&1; echo "dco audit $?" >> $D/status
echo done >> $D/status
