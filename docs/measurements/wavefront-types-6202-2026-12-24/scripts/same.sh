#!/bin/bash
# same.sh DIR_A DIR_B: compares the objects by name; both sides must have the same, nonzero count.
a=$(cd $1 && find . -name '*.o' | sort); b=$(cd $2 && find . -name '*.o' | sort)
na=$(echo "$a" | grep -c .); nb=$(echo "$b" | grep -c .)
[ "$a" = "$b" ] && [ $na -gt 1500 ] || echo "WARNING: $na and $nb objects, lists $( [ "$a" = "$b" ] && echo equal || echo differ)"
d=0; for f in $a; do cmp -s $1/$f $2/$f || { d=$((d+1)); [ $d -le 20 ] && echo "differs: $f"; }; done; echo "$na compared with $nb, $d differ"
