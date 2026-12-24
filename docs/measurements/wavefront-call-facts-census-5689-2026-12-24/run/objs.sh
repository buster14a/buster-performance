#!/bin/bash
# objs.sh W: only the objects of the arms b, s and k, all at once
W=$1; R=$W/rt; O=$R/obj; cd $R
for u in lnk radbin sqlite3; do
    $W/bin/wf-opt-roomy -O2 -w -mcx16 -c $u.i -o $O/$u.b.o & $W/bin/wf-opt-roomy -O2 -w -mcx16 -c $u.subst.i -o $O/$u.s.o &
done; wait
for u in lnk radbin sqlite3; do clang -O1 -w -mcx16 -c $u.check.i -o $O/$u.k.o & done; wait
for u in lnk radbin sqlite3; do for a in b s; do printf '%s %s .text %s\n' $u $a $(size -A $O/$u.$a.o | awk '$1 ~ /^\.text/ {s+=$2} END {print s}'); done; echo "$u direct $(size -A $W/obj/$u.o | awk '$1 ~ /^\.text/ {s+=$2} END {print s}')"; done
