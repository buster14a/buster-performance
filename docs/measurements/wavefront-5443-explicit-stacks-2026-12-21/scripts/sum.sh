#!/bin/sh
# usage: sum.sh DIR: after-itself ratios to main per corpus and pad: inline, g5 (main-again)
cd /home/david/buster-fast-bench/5443-claude/$1
for c in sqlite3 lua33 musl1268 ctest220 raddbg radbin lnk; do
  line="$c"
  for p in 0 16 32 48 1040; do
    f=$c-p$p.txt
    [ -f $f ] || continue
    i=$(grep -E '^  inline ' $f | sed -n 's/.*to main: after itself \([0-9.]*\).*/\1/p')
    g=$(grep -E '^  g5 ' $f | sed -n 's/.*to main: after itself \([0-9.]*\).*/\1/p')
    a=$(grep -E '^  main-again ' $f | sed -n 's/.*to main: after itself \([0-9.]*\).*/\1/p')
    line="$line | p$p $i $g ($a)"
  done
  echo "$line"
done
