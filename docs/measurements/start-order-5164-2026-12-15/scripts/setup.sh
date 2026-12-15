#!/bin/bash
# #5164: the start order from the 9700X's own Release build. Builds the head with the current list (old), traces
# `assemble` and `link-foreign` on it, writes the new list's body, and builds the same revision with it (new). Each
# build and trace holds the lock on its own.
set -u
D=~/buster-fast-bench/5156-claude/start-order
mkdir -p $D/out
cd $D
export EXCLUSIVE_OWNER=claude-5164 EXCLUSIVE_TITLE="Finish #5156's follow-ups (#5164)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5164
X=~/buster-fast-bench/exclusive.sh
REV=90d6c7416e6b110a28acc519365827b02eee9eef
if [ ! -d old ]; then
  git clone -q --no-checkout https://github.com/buster14a/buster.git old || exit 1
  git -C old fetch -q origin claude/sleepy-curie-s72bp4 || exit 1
  git -C old checkout -q $REV || exit 1
  git -C old worktree add -q --detach $D/new $REV || exit 1
fi
git -C old rev-parse HEAD > out/rev
$X bash -c "cd $D/old && ./build.sh --config Release" > out/build-old.log 2>&1
echo "build old exit $?" >> out/status.txt
# The traced inputs: a three-line .s file, and a clang-built hello program's object with clang's own lld command line.
printf '.text\n.globl f\nf: ret\n' > f.s
printf '#include <stdio.h>\nint main(void) { puts("hello"); return 0; }\n' > hello.c
clang -O2 -c hello.c -o hello.o || exit 1
line=$(clang -### -fuse-ld=lld hello.o -o hello.out 2>&1 | tail -n 1)
eval "args=($line)"
printf '%q ' "${args[@]:1}" > out/link-args.txt
rm -f out/assemble.txt out/link.txt
C=$D/old/build/compiler
$X bash -c "BUSTER_EXIT_HELPER=0 $C start-trace $D/out/assemble.txt $C assemble -o /dev/shm/so-f.o $D/f.s" > out/trace-assemble.log 2>&1
echo "trace assemble exit $?" >> out/status.txt
$X bash -c "BUSTER_EXIT_HELPER=0 $C start-trace $D/out/link.txt $C link-foreign $(cat out/link-args.txt) -o $D/hello-link" > out/trace-link.log 2>&1
echo "trace link exit $?" >> out/status.txt
readelf -sW $C > out/symbols.txt
$C start-order out/symbols.txt out/assemble.txt out/link.txt > out/body.txt 2> out/start-order.err
echo "start-order exit $?" >> out/status.txt
rm -f /dev/shm/so-f.o
echo setup-done >> out/status.txt
