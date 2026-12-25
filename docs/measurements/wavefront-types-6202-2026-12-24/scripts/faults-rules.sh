#!/bin/bash
# faults6.sh NAME...: each fault in a copy of the tree, against wf_gates' build, self and opt groups
S=/tmp/claude-0/s/828884553907/scratchpad; . $S/env.sh
for n in "$@"; do T=$S/fault6/$n; rm -rf $T; mkdir -p $T; git -C /home/user/main-wt archive HEAD | tar -x -C $T; python3 $S/faults6.py $n $T || { echo "$n: NOT PLANTED"; continue; }
 (cd $T; git init -q .; git add -A > /dev/null 2>&1; timeout 1500 $S/wf_gates --only build,self,opt --arch vector --inputs /home/user/wf-inputs --repo $T > $S/fault6/$n.log 2>&1); x=$?
 echo "$n: exit $x | $(grep -E '^\[[a-z]*\] FAIL' $S/fault6/$n.log | cut -c1-110 | sort -u | head -6 | tr '\n' ';')"; rm -rf $T; done
