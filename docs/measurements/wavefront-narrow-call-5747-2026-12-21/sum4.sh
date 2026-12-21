#!/bin/sh
# usage: sum4.sh DIR — after-itself ratios to main (copy a) of head (copy a), main-b and head-b, per corpus and pad
cd /home/david/buster-fast-bench/5669-claude/$1
for c in sqlite3 lua33 musl1268 ctest220 raddbg radbin lnk; do
  line="$c"
  for p in 0 16 32 48 1040; do
    f=$c-p$p.txt
    [ -f $f ] || continue
    r() { grep -E "^  $1 " $f | sed -n 's/.*to main: after itself \([0-9.]*\).*/\1/p'; }
    line="$line | p$p head $(r head) main-b $(r main-b) head-b $(r head-b)"
  done
  echo "$line"
done
