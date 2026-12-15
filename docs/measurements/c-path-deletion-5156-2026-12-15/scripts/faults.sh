#!/bin/bash
# #5156: where a small link-foreign's page faults land, main's base against the head: a clang-built hello program's
# object linked with clang's own lld command line, 20 runs each under perf stat, then one under perf record's page
# faults with their data addresses, grouped by the executable's sections. Every run holds the lock on its own.
set -u
D=~/buster-fast-bench/5156-claude
P=$D/faults
mkdir -p $P
cd $P
export EXCLUSIVE_OWNER=claude-5156 EXCLUSIVE_TITLE="Delete the C compile path from main (#5156)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5156
X=~/buster-fast-bench/exclusive.sh
printf '#include <stdio.h>\nint main(void) { puts("hello"); return 0; }\n' > hello.c
clang -O2 -c hello.c -o hello.o || exit 1
line=$(clang -### -fuse-ld=lld hello.o -o hello.out 2>&1 | tail -n 1)
eval "args=($line)"
printf '%q ' "${args[@]:1}" > link-args.txt
for arm in base head; do
  readelf -SW $D/$arm/build/compiler > sections-$arm.txt
  $X bash -c "for i in \$(seq 1 20); do taskset -c 2 perf stat -x, -e page-faults,task-clock,instructions:u -- $D/$arm/build/compiler link-foreign $(cat link-args.txt) -o $P/out-$arm 2>&1 >/dev/null | awk -F, '{printf \"%s\\t\", \$1}'; echo; done" > stat-$arm.tsv 2> stat-$arm.err
  echo "stat $arm exit $?" >> status.txt
  $X bash -c "taskset -c 2 perf record -q -e page-faults -c 1 -d -o $P/pf-$arm.data -- $D/$arm/build/compiler link-foreign $(cat link-args.txt) -o $P/out-$arm" > record-$arm.log 2>&1
  echo "record $arm exit $?" >> status.txt
  perf script -i pf-$arm.data -F ip,sym,addr > pf-$arm.txt 2>/dev/null
done
echo faults-done >> status.txt
