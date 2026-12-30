#!/bin/bash
# icount.sh LEVEL DRIVER...: callgrind's instruction counts, units side by side
S=/tmp/claude-0/s/848741719886/scratchpad; lvl=$1; shift; cd /dev/shm/h
one() { valgrind --tool=none true 2>/dev/null; n=$(valgrind --tool=callgrind --callgrind-out-file=/dev/null $1 ${2//,/ } -w -c $3 -o /dev/shm/ic.$$.$4.o 2>&1 | sed -n 's/.*Collected : //p'); echo "$3 $5 $n"; rm -f /dev/shm/ic.$$.$4.o; }
export -f one; i=0; k=0
for d in "$@"; do for u in hdr.c imm.c shell.i sqlite3.i lnk.i; do i=$((i+1)); echo "$d $lvl $u $i $k"; done; k=$((k+1)); done | xargs -P 4 -L 1 bash -c 'one "$0" "$1" "$2" "$3" "$4"' | sort -k1,1 -k2,2n | awk '{ if ($1!=u) { if (u) print ""; u=$1; b=$3; printf "%-12s %12d", $1, $3 } else printf " %12d %.4f", $3, $3/b } END { print "" }'
