#!/bin/bash
# one run of one generator: mixed.sh GEN SEED N HOW
S=/tmp/claude-0/s/784911910304/scratchpad; cd $S/t/$1; ./run.sh $2 $3 $4 2>&1 | sed "s/^/$1 /"
[ -z "$KEEP" ] && [ "$(awk '$3==1' $2.$4/p.txt | wc -l)" = 0 ] && rm -f $2.$4/h $2.$4/*.o $2.$4/h.c
exit 0
