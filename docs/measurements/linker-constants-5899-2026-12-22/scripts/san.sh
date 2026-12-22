#!/bin/bash
# The three sanitizers on m2's tree, one build after another: the linker suites, then the daemon's test with the
# instrumented buster-ld, whose daemon must stop with status 0
cd /home/user/buster/build/5899/head || exit 1
fail=0; CL=/root/.cache/buster/toolchain/4444af0bee44de2d/llvm-23.1.4/bin/clang
for s in ${@:-memory address thread}; do
    BUSTER_SANITIZER=$s ./build.sh --config Release > ../san-$s.build 2>&1 || { echo "$s build failed"; tail -5 ../san-$s.build; fail=1; continue; }
    timeout 900 build/compiler test-foreign > ../san-$s.foreign 2>&1 & a=$!
    timeout 900 build/compiler test-executable > ../san-$s.exe 2>&1; y=$?
    TMPDIR=/dev/shm timeout 900 ../test-daemon $PWD/build/buster-ld $CL > ../san-$s.daemon 2>&1; z=$?
    wait $a; x=$?
    d=$(sed -n 's/.*the files are in //p' ../san-$s.daemon)
    echo "$s: test-foreign $x, test-executable $y, daemon $z ($(tail -1 ../san-$s.daemon | cut -c1-60)), reports $(cat ../san-$s.foreign ../san-$s.exe ../san-$s.daemon ${d:+$d/daemon.log} | grep -aicE 'WARNING: (Memory|Thread)Sanitizer|ERROR: (Address|Leak)Sanitizer|runtime error:')"
    [ $x = 0 ] && [ $y = 0 ] && [ $z = 0 ] || fail=1
done
echo "sanitizers done, fail=$fail"; exit $fail
