#!/bin/bash
# #5156: the small link's faults with both executables' page caches made alike: each copied by cp (written the same
# way), then 20 runs of each copy, alternating, under perf stat; then one perf record of each copy's page faults.
set -u
D=~/buster-fast-bench/5156-claude
P=$D/faults
cd $P
export EXCLUSIVE_OWNER=claude-5156 EXCLUSIVE_TITLE="Delete the C compile path from main (#5156)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5156
X=~/buster-fast-bench/exclusive.sh
for arm in base head; do rm -f copy-$arm; cp $D/$arm/build/compiler copy-$arm; done
$X bash -c "for i in \$(seq 1 20); do for arm in base head; do printf '%s\t' \$arm; taskset -c 2 perf stat -x, -e page-faults,task-clock -- $P/copy-\$arm link-foreign $(cat link-args.txt) -o $P/out-\$arm 2>&1 >/dev/null | awk -F, '{printf \"%s\\t\", \$1}'; echo; done; done" > stat-copies.tsv 2>&1
echo "copies exit $?" >> status.txt
for arm in base head; do
  $X bash -c "taskset -c 2 perf record -q -e page-faults -c 1 -d -o $P/pfc-$arm.data -- $P/copy-$arm link-foreign $(cat link-args.txt) -o $P/out-$arm" > /dev/null 2>&1
  perf script -i pfc-$arm.data -F ip,sym,addr > pfc-$arm.txt 2>/dev/null
done
rm -f copy-base copy-head
echo copies-done >> status.txt
