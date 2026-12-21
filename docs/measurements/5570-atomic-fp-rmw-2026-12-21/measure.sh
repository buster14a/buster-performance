#!/usr/bin/bash
# 9700X paired 1% gate for buster#5570 (atomic floating-point RMW and seq_cst stores): base a = main, head b.
# Adapted from opencode-deepseek-1pct-20261221-5570-b1226c6/measure.sh; each run takes the lock on its own.
set -euo pipefail
umask 077
cd "$(dirname "$0")"
w=$PWD
clang="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
"$clang" --version | head -1 > toolchain.txt
grep -q '23.1.4' toolchain.txt
[[ $(cat /sys/devices/system/cpu/cpu2/topology/thread_siblings_list) == 2 ]]
export EXCLUSIVE_OWNER=claude-5570 EXCLUSIVE_TITLE='Wavefront #5570 atomic floating-point RMW and seq_cst stores, 1% gate' EXCLUSIVE_LINK=https://claude.ai/code/session_01TiDLnur6LLrL9PFCGisDpu
lock="$HOME/buster-fast-bench/exclusive.sh"
run() { local elapsed=$1; shift; timeout -k 5 1800 "$lock" timeout -k 3 "$elapsed" "$@"; }
rm -f outcomes.tsv finished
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
        "$1/wf_bench" --cpu 2 --reps 49 --repeat 2 --sibling-max 1 --raw "$1/$2.raw" --pair -- A "$1/$3" -w -c "$1/$4.c" -o "$1/objects/$2-a.o" ::: B "$1/$5" -w -c "$1/$4.c" -o "$1/objects/$2-b.o";
        rc=$?; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; exit "$rc"
      ' gate "$w" "$tag" "$x1-$pad" "$x" "$x2-$pad" > "$tag.log" 2>&1 || r=$?
      printf '%s\t%s\n' "$tag" "$r" >> outcomes.tsv
    done
  done
done
for x in sqlite3 shell; do
  if cmp -s "objects/$x-0-ab-a.o" "objects/$x-0-ab-b.o"; then echo "$x identical" >> identity.txt; else echo "$x DIFFER" >> identity.txt; fi
done
sha256sum objects/*-0-ab-*.o >> identity.txt
date -u +%FT%TZ > finished
