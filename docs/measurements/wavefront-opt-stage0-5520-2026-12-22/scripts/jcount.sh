#!/bin/bash
# jcount.sh UNIT.c: exit status and first message of clang, -O0, the optimizing driver, and the two builds without its first lowering
B=${WORK:?the work directory}/bin; u=$1; n=${u%.c}
clang -std=gnu17 -w -fsyntax-only $u > /dev/null 2>&1; r="$n	$?"
for d in "wf-cc -w" "wf-opt -w -O2" "wf-opt-j1 -w -O2" "wf-opt-j2 -w -O2"; do t=$(timeout 10 $B/$d -c $u -o $n.$$.o 2>&1); s=$?; o=no; [ -e $n.$$.o ] && o=yes; rm -f $n.$$.o; r="$r	$s/$o/$(printf '%s' "$t" | head -1 | sed 's/^fatal error: [^:]*: //; s/^wavefront[^:]*: //' | cut -c1-90 | tr '\t' ' ')"; done; printf '%s\n' "$r"
