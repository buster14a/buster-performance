#!/bin/bash
# queue-only.sh GROUP: what only the merge queue's CI runs, with its own commands (drawn.yml, hosts.yml), on the tree in W (/home/user/buster).
S=/tmp/claude-0/s/807251852245/scratchpad W=${W:-/home/user/buster}; L=$S/queue-only-$(basename $W); mkdir -p $L; cd $W || exit 1
export PATH=$(ls -d ~/.cache/buster/toolchain/*/llvm-23.1.4)/bin:$PATH; export CLANG=$(command -v clang) BUSTER_TOOLCHAIN=path
say() { echo "$1: exit $2 $(tail -1 $L/$1.log | cut -c1-160)"; }
case $1 in
fl1) export BUSTER_HOST_ARCH=vector BUSTER_SANITIZER=address BUSTER_SANITIZER_OPTIMIZATION=3 BUSTER_FUZZ_AVAILABLE=1 BUSTER_LINKER=lld
    export ASAN_OPTIONS=halt_on_error=1:abort_on_error=0:exitcode=86:detect_leaks=1:detect_stack_use_after_return=1:strict_string_checks=1:check_initialization_order=1 UBSAN_OPTIONS=halt_on_error=1:exitcode=86
    for e in fuzz fuzz_entry_override fuzz_entry_probe; do
        BUSTER_FUZZ_ENTRY=src/tests/$e.c timeout 1200 ./build.sh --config Release > $L/build-$e.log 2>&1; say build-$e $?
        c=$(BUSTER_FUZZ_ENTRY=src/tests/$e.c ./build.sh print-output --config Release); $c --help > $L/help-$e.log 2>&1; say help-$e $?
        [ $e = fuzz ] || grep -E '^build\.sh: Release: ' $L/build-$e.log
        rm -rf $L/corpus-$e; mkdir -p $L/corpus-$e; printf 'int f(int x) { return x + 1; }\n' > $L/seed.c
        clang -c -march=x86-64 $L/seed.c -o $L/corpus-$e/object.elf; clang -shared -fPIC $L/seed.c -o $L/corpus-$e/shared.elf; printf 'SECTIONS { .text : { *(.text*) } }\n' > $L/corpus-$e/script.ld
        [ $e = fuzz_entry_probe ] || { timeout 300 $c --fuzz -seed=133 -runs=$([ $e = fuzz ] && echo 10000 || echo 100) -max_len=65536 -timeout=10 -rss_limit_mb=4096 -artifact_prefix=$L/ $L/corpus-$e > $L/run-$e.log 2>&1; say run-$e $?; }
    done;;
fw1) for x in v4 v3; do rm -rf $L/corpus-$x; mkdir -p $L/corpus-$x; n=0; while IFS= read -r -d '' f; do cp -- "$f" $L/corpus-$x/seed-$n; n=$((n + 1)); done < <(find src/samples/compiler -name '*.c' -size -16k -print0 | head -z -n 400)
        timeout 400 $S/fz/$x -seed=133 -runs=3000 -max_len=16384 -timeout=10 -rss_limit_mb=4096 -artifact_prefix=$L/ $L/corpus-$x > $L/fw-$x.log 2>&1; say fw-$x $?; done;;
v3) clang -std=c17 -O2 -Wall -Wextra -Werror src/tests/compiler/gates.c -o $L/wf_gates; timeout 3000 $L/wf_gates ${2:+--only $2} --arch v3 --linker clang --inputs /tmp/wf-inputs --clang $CLANG --tmp $(mktemp -d /dev/shm/wfg-XXXX) > $L/v3-${2%%,*}.log 2>&1; say v3-${2%%,*} $?;;
v4) clang -std=c17 -O2 -Wall -Wextra -Werror src/tests/compiler/gates.c -o $L/wf_gates4; timeout 3000 $L/wf_gates4 ${2:+--only $2} --arch vector --inputs /tmp/wf-inputs --clang $CLANG --tmp $(mktemp -d /dev/shm/wfg-XXXX) > $L/v4-${2%%,*}.log 2>&1; say v4-${2%%,*} $?;;
esac
