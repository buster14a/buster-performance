#!/bin/bash
# g4b.sh PART [ARGUMENT...]: one part of 4b's gate on the 9700X, on src4b, with CI's clang
D=/home/david/buster-fast-bench/claude-6269-gates; W=$D/src4b L=$D/log4b; mkdir -p $L; cd $W || exit 1
export PATH=$D/tools/bin:$PATH CLANG=$D/tools/bin/clang BUSTER_TOOLCHAIN=path BUSTER_HOST_ARCH=vector; F="-std=c17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing"; b=$(date +%s); p=$1; shift
took() { echo "$(( $(date +%s) - b )) s"; }
tests() { nice -n 0 $1 parallel --jobs 8 --timeout 110 < ${3:-src/buster/tools/ci/correctness.tests} > $L/$2.log 2>&1; echo "$2 tests: exit $?, $(grep '^parallel: .* passed' $L/$2.log | tail -1), $(took)"; grep -E "^== .*: (failed|timed out|stopped)" $L/$2.log | cut -c1-160; }
case $p in
code) clang $F src/buster/tools/ci/same-code.c -o $D/same-code && $D/same-code --strict revisions $D/sc $1 HEAD > $L/code.log 2>&1; echo "same-code: exit $?, $(took); $(tail -1 $L/code.log)"; grep -h "linked:\|evidence result" $L/code.log | cut -c1-120;;
row) c=$1; ./build.sh --config $c > $L/build-$c.log 2>&1; echo "$c build: exit $?, $(took)"; tests $(./build.sh print-output --config $c) $c;;
san) s=$1; export BUSTER_SANITIZER=$s BUSTER_SANITIZER_OPTIMIZATION=3 RUNNER_TEMP=$D/t-$s GITHUB_ENV=$D/env-$s; rm -rf $D/t-$s; mkdir $D/t-$s; : > $GITHUB_ENV; clang $F src/buster/tools/ci/sanitizers.c -o $D/t-$s/sanitizers && $D/t-$s/sanitizers configure $D/t-$s/reports > $L/conf-$s.log 2>&1 && $D/t-$s/sanitizers probe $D/t-$s/probes > $L/probe-$s.log 2>&1; echo "$s ready: exit $?"; set -a; . $GITHUB_ENV; set +a
    ./build.sh --config Release > $L/build-$s.log 2>&1; echo "$s build: exit $?, $(took)"; tests $(./build.sh print-output --config Release) $s; $D/t-$s/sanitizers audit $D/t-$s/reports > $L/audit-$s.log 2>&1; echo "$s audit: exit $?, $(tail -1 $L/audit-$s.log | cut -c1-120)";;
gates) n=$1; shift; t=$(mktemp -d /dev/shm/claude-6269-XXXX); trap 'rm -rf "$t"' EXIT; [ -x $D/wf_gates4b ] || clang $F src/tests/compiler/gates.c -o $D/wf_gates4b -lm || exit 1; $D/wf_gates4b "$@" --arch vector --inputs $D/inputs --clang $CLANG --tmp $t > $L/gates-$n.log 2>&1; echo "gates $n: exit $?, $(took), $(grep -c 'GATE.*: PASS' $L/gates-$n.log) passed; $(tail -1 $L/gates-$n.log | cut -c1-100)"; grep "GATE.*FAIL" $L/gates-$n.log | head -5 | cut -c1-160;;
esac
