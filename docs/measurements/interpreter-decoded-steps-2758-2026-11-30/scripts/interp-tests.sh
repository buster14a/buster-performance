#!/bin/bash
# interp-tests.sh BINARY LABEL: the interpreter-related CI commands (tools/ci/correctness.tests) with BINARY, each's exit status.
B=$1; L=$2
S=${SCRATCH:?set SCRATCH to a work directory}
cd /home/user/buster
mkdir -p $S/tests/$L
export BUSTER_COMPILER=$B BUSTER_PARALLEL_CPUS=${CPUS:-1}
run() { local name=$1; shift; "$@" > $S/tests/$L/$name.log 2>&1; echo "$name $?"; }
run test-interpreter $B test-interpreter
run test-interpreter-native $B test-interpreter-native
run test-interpreter-link $B test-interpreter-link
run test-ir-interpreter $B test-ir-interpreter
run test-ir-reduce $B test-ir-reduce
run interpret-ir-1 $B interpret-ir --result --bind 100=fegetround tests/ir/libm-call.ir
run self-test $B test-ssa-source --typed --tier1 --self-test
run generate48 $B test-ssa-source --typed --tier1 --generate 48 --clang clang
run generate24-lifetimes $B test-ssa-source --tier1 --generate 24 --seed 141 --lifetimes --clang clang
run private-values $B test-ssa-source --typed --tier1 --lifetimes --clang clang tests/ir-source/private-values.c
run interpreter-source $B test-ssa-source --typed tests/interpreter/source.c
run interpreter-source-large $B test-ssa-source --typed --tier1 -DBUSTER_INTERPRETER_LARGE_WORDS=64 tests/interpreter/source.c
run units bash -c "$B interpret-c tests/interpreter/units-main.c tests/interpreter/units-library.c | cmp - <(printf 'typed units: 1\n')"
run register-aggregates $B test-ssa-source --typed --tier1 --clang clang tests/ir-source/register-aggregates.c
run test-ssa-ir $B test-ssa-ir
run fences $B test-ssa-source --clang clang tests/ir-source/fences.c
run atomics $B test-ssa-source --clang clang tests/ir-source/atomics.c
run atomic-stores $B test-ssa-source --typed --tier1 --clang clang tests/ir-source/atomic-stores.c
run overflow-builtins $B test-ssa-source --typed --tier1 --clang clang tests/ir-source/overflow-builtins.c
run volatiles $B test-ssa-source --typed --tier1 --clang clang tests/ir-source/volatiles.c
run volatile-vectors $B test-ssa-source --tier1 --clang clang tests/ir-source/volatile-vectors.c
