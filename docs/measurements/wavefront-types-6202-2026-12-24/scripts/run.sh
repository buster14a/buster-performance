#!/bin/bash
# run.sh TAG:UNIT...: traces each in parallel, after deleting what an earlier run left, and waits for all
S=/tmp/claude-0/s/828884553907/scratchpad
for x in "$@"; do rm -f $S/step/s2-${x%%:*}-${x#*:}.txt $S/step/s2-${x%%:*}-${x#*:}.log; done
for x in "$@"; do $S/step/lua.sh ${x%%:*} ${x#*:} > /dev/null 2>&1 & done; wait
for x in "$@"; do echo "$x $(cat $S/step/s2-${x%%:*}-${x#*:}.log)"; done
