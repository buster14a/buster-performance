#!/usr/bin/env bash
# isat.sh: builds src/tests/isa.c as CI does and runs it
CL=/root/.cache/buster/toolchain/4444af0bee44de2d/llvm-23.1.4/bin/clang; O=/tmp/claude-0/s/744440734721/scratchpad/isat; mkdir -p $O; cd /home/user/buster
mapfile -d '' -t Z < <(BUSTER_HOST_ARCH=vector ./build.sh print-host-flags); mapfile -d '' -t V < <(BUSTER_HOST_ARCH=v3 ./build.sh print-host-flags)
$CL -std=c17 -O2 -Isrc "${Z[@]}" -DBUSTER_ISA_TEST_REF -Wall -Wextra -Werror -c src/tests/isa.c -o $O/ref.o & $CL -std=c17 -O2 -Isrc "${V[@]}" -DBUSTER_ISA_TEST_EMU -Wall -Wextra -Werror -c src/tests/isa.c -o $O/emu.o & $CL -std=c17 -O2 -march=x86-64 -DBUSTER_ISA_TEST_MAIN -Wall -Wextra -Werror -c src/tests/isa.c -o $O/main.o & wait
$CL $O/ref.o $O/emu.o $O/main.o -o $O/test && $O/test --repo . --require-avx512 "$@"; echo "exit $?"
