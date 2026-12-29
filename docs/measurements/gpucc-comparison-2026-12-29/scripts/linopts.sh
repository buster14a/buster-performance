#!/bin/bash
# linopts.sh OPTS: which of the kernel's options buster-cc refuses, one at a time on an empty function.
R=$(cd "$(dirname "$0")" && pwd); echo 'int f(void) { return 1; }' > $R/out/one.c
while IFS=$'\t' read -r n o; do [ "$n" -ge 100 ] || continue; case $o in -W*) continue;; esac; $R/bin/buster-cc -c $o $R/out/one.c -o $R/out/one.o > $R/out/one.log 2>&1 && echo "ok $n $o" || echo "REFUSED $n $o  $(head -1 $R/out/one.log | cut -c1-120)"; done < $1
