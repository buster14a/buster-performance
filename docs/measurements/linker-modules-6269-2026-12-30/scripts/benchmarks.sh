#!/bin/bash
# samecode4b.sh: the assembly of buster-ld and the six benchmarks as one file each: today's sources (wt-modules) against 4b's (wt-mod4b), four at a time
S=/tmp/claude-0/s/807251852245/scratchpad; M=$S/m4a; O=$M/sc; mkdir -p $O; A=/home/user/wt-modules B=/home/user/wt-mod4b
export PATH=$(ls -d ~/.cache/buster/toolchain/*/llvm-23.1.4)/bin:$PATH
F="-std=gnu17 -O3 -S -fno-verbose-asm -include /tmp/claude-0/s/807251852245/scratchpad/m4a/fixed.h -Isrc -fwrapv -funsigned-char -fno-strict-aliasing -march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5 -w -ffunction-sections -fno-stack-protector -DBUSTER_HOST_STATIC=1"
{ echo "cd $A && clang $F src/buster/app/ld.c -o $O/ld.a.s"; echo "cd $B && clang $F src/buster/unity/buster-ld.c -o $O/ld.b.s"
for p in lane:lanes import:import write:executable resolve:foreign link:link floors:floors; do echo "cd $A && clang $F -DBUSTER_EXECUTABLE_UNIT src/buster/tools/dev/${p%%:*}_benchmark.c -o $O/${p%%:*}.a.s"; echo "cd $B && clang $F src/buster/unity/benchmark-${p##*:}.c -o $O/${p%%:*}.b.s"; done; } | xargs -P 4 -I{} bash -c '{} || echo "FAILED: {}"'
for p in ld lane import write resolve link floors; do echo "== $p: $($B/build/same-code --strict text $p $O/$p.a.s $O/$p.b.s 2>&1 | tail -4 | cut -c1-300)"; done
