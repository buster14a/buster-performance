#!/bin/bash
# ctime.sh TREE PROGRAM [SED]: CPU seconds of compiling and linking one driver as drivers.flags has it, the flags after the sed command
CL=$(ls -d ~/.cache/buster/toolchain/*/llvm-*/bin/clang | head -1); cd $1; n=$2; mapfile -d '' -t H < <(BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags 2>/dev/null); F=$(sed -n "s/^buster-$n compile //p" src/buster/app/drivers.flags | sed -E "$3"); L=$(sed -n "s/^buster-$n link //p" src/buster/app/drivers.flags | sed -E "$3")
S=src/buster/app/$n.c; [ $n = wf ] && S=src/tests/compiler/driver.c; TIMEFORMAT="%U"; echo "$1 buster-$n $3: compile $( { time $CL "${H[@]}" $F -Isrc -c $S -o /dev/shm/ct.$n.o 2>/dev/null; } 2>&1 ) s, link $( { time $CL "${H[@]}" /dev/shm/ct.$n.o -o /dev/shm/ct.$n $L 2>/dev/null; } 2>&1 ) s"
