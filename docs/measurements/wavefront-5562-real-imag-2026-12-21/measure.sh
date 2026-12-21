#!/usr/bin/bash
set -euo pipefail
umask 077
cd "$(dirname "$0")"
printf 'start %s %s %s\n' "$$" "$(date +%T)" "$(ps -o ppid= -p $$)" >> starts.log
w=$PWD
clang="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
"$clang" --version | head -1 > toolchain.txt
grep -q '23.1.4' toolchain.txt
[[ $(cat /sys/devices/system/cpu/cpu2/topology/thread_siblings_list) == 2 ]]
export EXCLUSIVE_OWNER=opencode-deepseek-max-5562
export EXCLUSIVE_TITLE='Wavefront #5562 complex component operators 1% gate'
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5562
exec 8> measure.lock
flock -n 8 || { echo "measure.sh already running" >&2; exit 111; }
rm -f outcomes.tsv finished gate-check.out
lock="$HOME/buster-fast-bench/exclusive.sh"
run() { local elapsed=$1; shift; timeout -k 5 300 "$lock" timeout -k 3 "$elapsed" "$@"; }
run 30 "$clang" -O2 a/tools/wavefront/wf_bench.c -o wf_bench -lm > build-bench.log 2>&1
for side in a b; do
  run 120 "$clang" -O3 -march=znver5 -fno-strict-aliasing -DNDEBUG -I"$side/src" -c "$side/tools/wavefront/wf_cc.c" -o "$side.o" > "build-$side.log" 2>&1
done
mkdir -p objects
for pad in 0 512 1024; do
  run 30 "$clang" -O2 -c -DWF_PAD_BYTES="$pad" a/tools/wavefront/wf_pad.c -o "pad-$pad.o" > "pad-$pad.log" 2>&1
  for side in a b; do
    run 30 "$clang" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start "pad-$pad.o" "$side.o" -o "$side-$pad" > "link-$side-$pad.log" 2>&1
  done
  for x in sqlite3 shell; do
    for order in aa ab ba; do
      x1=a; x2=b
      case "$order" in aa) x2=a;; ba) x1=b; x2=a;; esac
      tag="$x-$pad-$order"
      r=0
      run 55 /usr/bin/bash -c '
        ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg;
        "$1/wf_bench" --cpu 2 --reps 49 --repeat 2 --sibling-max 1 --raw "$1/$2.raw" --pair -- A "$1/$3" -I"$1/inputs" -w -c "$1/inputs/$4.c" -o "$1/objects/$2-a.o" ::: B "$1/$5" -I"$1/inputs" -w -c "$1/inputs/$4.c" -o "$1/objects/$2-b.o";
        rc=$?; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; exit "$rc"
      ' gate "$w" "$tag" "$x1-$pad" "$x" "$x2-$pad" > "$tag.log" 2>&1 || r=$?
      printf '%s\t%s\n' "$tag" "$r" >> outcomes.tsv
    done
  done
done
date -u +%FT%TZ > finished
