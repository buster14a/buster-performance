#!/bin/bash
# usage: cmp.sh TAG -- per function: link TAG/fN.o and cl/fN.o with m_fN.c, run both, report differences
tag="$1"; bad=0; crash=0
for fn in $(cat fns.txt); do
  clang -O0 -w m_$fn.c $tag/$fn.o -o /tmp/claude-0/s/638718674231/scratchpad/lit/xw 2>/dev/null
  clang -O0 -w m_$fn.c cl/$fn.o -o /tmp/claude-0/s/638718674231/scratchpad/lit/xc 2>/dev/null
  rc=0; o1=$(timeout 5 ./xc); o2=$(timeout 5 ./xw 2>/dev/null) || rc=$?
  if [ $rc -ne 0 ]; then crash=$((crash+1)); echo "CRASH $fn rc=$rc $(sed -n 2p $tag/$fn.c | cut -c1-110)"; elif [ "$o1" != "$o2" ]; then bad=$((bad+1)); echo "DIFF $fn $(sed -n 2p $tag/$fn.c | cut -c1-110)"; fi
done
echo "$tag: diff=$bad crash=$crash of $(wc -l < fns.txt)"
