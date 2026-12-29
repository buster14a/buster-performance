#!/bin/bash
# rows.sh CONFIG: one row of the queue's "Tests on Ubuntu (vector)": Release at -O3 with this sanitizer, and all of correctness.tests on it.
S=/tmp/claude-0/s/807251852245/scratchpad W=$S/rows; cd $W || exit 1; mkdir -p $S/rowlogs
export PATH=$(ls -d ~/.cache/buster/toolchain/*/llvm-23.1.4)/bin:$PATH; export CLANG=$(command -v clang) BUSTER_TOOLCHAIN=path BUSTER_HOST_ARCH=vector TSAN_OPTIONS=halt_on_error=1:exitcode=86 
[ $1 = none ] || export BUSTER_SANITIZER=$1 BUSTER_SANITIZER_OPTIMIZATION=3
./build.sh --config Release > $S/rowlogs/build-$1.log 2>&1; s=$?; echo "$(date -u +%H:%M) $1 build: exit $s"
c=$(./build.sh print-output --config Release)
$c parallel --jobs 4 --timeout 1200 < src/buster/tools/ci/correctness.tests > $S/rowlogs/$1.log 2>&1; s=$?; echo "$(date -u +%H:%M) $1: exit $s $(grep "^parallel: 19" $S/rowlogs/$1.log | tail -1)"
grep -E "^(FAIL|fail|--- )|: failed|: timed out|passed|exit status" $S/rowlogs/$1.log | grep -v "0 failed" | cut -c1-200 | tail -12
