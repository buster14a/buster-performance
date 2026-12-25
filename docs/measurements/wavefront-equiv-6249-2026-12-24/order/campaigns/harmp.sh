#!/bin/bash
# harmp.sh SUSPECTS COUNT TRIES RUNS JOBS: harm6 on parts of 100 suspects, JOBS at once
cd /tmp/claude-0/s/784911910304/scratchpad/t/ordfz; rm -rf parts.$$; mkdir parts.$$; split -l 100 -d -a 4 $1 parts.$$/p
one() { PART=$$_$(basename $1) nice -n 19 python3 harm6.py $2 $3 $4 < $1 > $1.out 2>&1; rm -f w4h/harm$$_$(basename $1)*; }
export -f one
ls parts.$$/p???? | xargs -P ${5:-4} -I{} bash -c "one {} $2 $3 $4"
cat parts.$$/*.out | awk '/^no allowed order/{a+=$(NF-2); b+=$NF; next} {print} END{print "no allowed order does the same: " a " of " b}'; rm -rf parts.$$
