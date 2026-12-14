#!/usr/bin/env bash
# usage: run-checks.sh OUTDIR  -- (not under the lock: each step takes it) pool checks for old/head/head12, batch
# against single for musl and syn, wf_gates on head and head12
set -uo pipefail
out=$(realpath -m "$1"); mkdir -p "$out"
D=$HOME/buster-fast-bench/4961-records-claude
L=$D/lock.sh
for t in old head head12; do
  $L "4961 records: pool check $t" 300 bash -c "cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; $D/poolcheck.sh $t $out/pool-$t; cat /proc/loadavg" > "$out/pool-$t.load" 2>&1
done
$L "4961 records: batch vs single" 300 bash -c "
  echo '# bvs.sh: bin/head = $(cat $D/head/SOURCE); bin/head12 = head + 2e0e9f80 + 12c79b4b (#4992)'
  cat /proc/loadavg
  for t in head head12; do echo \"== bin/\$t\"; for s in musl syn; do $D/bvs.sh $D/bin/\$t/buster-wf-cc /dev/shm/4961rec-bvs-\$t-\$s \$s; done; done
  cat /proc/loadavg" > "$out/batch-vs-single.txt" 2>&1
for t in head head12; do
  $L "4961 records: wf_gates $t" 540 bash -c "cd $D/$t && cat /proc/loadavg && $D/bin/$t/wf_gates --repo $D/$t; echo wf_gates exit=\$?; cat /proc/loadavg" > "$out/wf_gates-$t.txt" 2>&1
done
echo done > "$out/DONE"
