#!/bin/bash
# many.sh BIN FROM TO COUNT ROUNDS JOBS OUT
S=/tmp/claude-0/s/784911910304/scratchpad
seq $2 $3 | xargs -P $6 -I{} bash -c "timeout 900 $S/t/vfz/camp.sh $1 {} $4 $5 > /dev/shm/vfz/v.{}.txt 2> /dev/shm/vfz/e.{}.txt; echo {} done"
cat $(seq -f /dev/shm/vfz/v.%g.txt $2 $3) | sort | uniq -c | sort -rn > $7
cat $(seq -f /dev/shm/vfz/e.%g.txt $2 $3) >> $7
