#!/bin/bash
# time.sh CPU OUT ROUNDS PROGRAM...: fresh processes of the chain, without the handover (a) and with it (b), in turn. NAME.args must be there: args/ with this machine's paths
here=$(cd "$(dirname "$0")" && pwd); cd $here; cpu=$1; out=$2; rounds=$3; shift 3; mkdir -p $out
cat /sys/devices/system/cpu/cpu$cpu/cpufreq/scaling_governor > $out/host; uname -r >> $out/host; cat /proc/loadavg >> $out/host
for ((i=1;i<=rounds;i++)); do for p in "$@"; do
  taskset -c $cpu ./pipe4 $p 6144 first > $out/$p.a.$i 2>/dev/null
  ENGINE=$here taskset -c $cpu ./pipe4 $p 6144 first > $out/$p.b.$i 2>/dev/null || echo "$p $i failed" >> $out/host
done; done; cat /proc/loadavg >> $out/host
