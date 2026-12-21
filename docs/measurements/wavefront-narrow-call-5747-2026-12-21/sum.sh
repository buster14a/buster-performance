#!/bin/sh
# usage: sum.sh DIR — after-itself ratios head/main and main-again/main per corpus and pad
cd /home/david/buster-fast-bench/5669-claude/$1
for c in sqlite3 lua33 musl1336 musl1268 ctest220 raddbg radbin lnk; do
  line="$c"
  for p in 0 16 32 48 1040; do
    f=$c-p$p.txt
    [ -f $f ] || continue
    h=$(grep -E '^  head ' $f | sed -n 's/.*to main: after itself \([0-9.]*\).*/\1/p')
    a=$(grep -E '^  main-again ' $f | sed -n 's/.*to main: after itself \([0-9.]*\).*/\1/p')
    line="$line | p$p $h ($a)"
  done
  echo "$line"
done
