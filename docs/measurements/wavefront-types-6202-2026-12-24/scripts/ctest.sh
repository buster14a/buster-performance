#!/bin/bash
# ctest.sh TAG...: 40 units of c-testsuite in one batch
S=/tmp/claude-0/s/828884553907/scratchpad; D=$(find /home/user/wf-inputs -type d -name "single-exec" | head -1); F=$(ls $D/000[0-4]*.c | head -40)
for t in "$@"; do rm -f $S/step/s2-$t-ctest.*; mkdir -p /dev/shm/ct-$t; done
for t in "$@"; do (cd /dev/shm/ct-$t; $S/step/step2 $S/step/s2-$t-ctest.txt $S/$t/buster-wf-cc -w -c $F > /dev/null 2> $S/step/s2-$t-ctest.log; ls | wc -l >> $S/step/s2-$t-ctest.log) & done; wait
for t in "$@"; do echo "$t $(tr '\n' ' ' < $S/step/s2-$t-ctest.log)"; done
