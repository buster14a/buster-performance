#!/bin/bash
# usage: kb.sh -> kernel/user cycles per mode for the lstrlib header closure
set -uo pipefail
D=~/buster-fast-bench/4961-session
T=/dev/shm/wfs_kb; mkdir -p $T
CL=~/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
$CL -O2 -static $D/scripts/kb.c -o $T/kb
(cd $D/corpora/lua-src && strace -e trace=openat $D/bin/base-cc-p0 -c -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX lstrlib.c -o $T/o.o 2>&1 | grep -v ENOENT | grep -v O_DIRECTORY | sed -n 's/.*openat([^,]*, "\([^"]*\)".*= \([0-9]*\)$/\1/p' | grep -v "o\.o$" > $T/rel.txt)
# resolve relative names against include dirs
: > $T/list.txt
while read -r f; do
  if [ -f "$f" ]; then echo "$(readlink -f "$f")" >> $T/list.txt; else
    for d in /usr/lib/llvm-*/lib/clang/*/include /usr/local/include /usr/include/x86_64-linux-gnu /usr/include $D/corpora/lua-src; do
      if [ -f "$d/$f" ]; then echo "$d/$f" >> $T/list.txt; break; fi
    done
  fi
done < $T/rel.txt
echo "files: $(wc -l < $T/list.txt) of $(wc -l < $T/rel.txt), bytes: $(cat $(cat $T/list.txt) | wc -c)"
cat /sys/kernel/mm/transparent_hugepage/enabled /sys/kernel/mm/transparent_hugepage/defrag
for m in "0 0" "0 1" "1 0" "1 1" "1 2" "1 3" "1 4" "6 1" "6 2"; do
  out=$(taskset -c 2 perf stat -r 400 -x, -e cycles:u,cycles:k,page-faults $T/kb ${m% *} $T/list.txt ${m#* } 2>&1)
  echo "mode $m $(echo "$out" | awk -F, '{ if ($3 ~ /page-faults/) printf "%s=%.1f ", $3, $1; else printf "%s=%.3fM ", $3, $1/1e6 }')"
done
rm -rf $T
