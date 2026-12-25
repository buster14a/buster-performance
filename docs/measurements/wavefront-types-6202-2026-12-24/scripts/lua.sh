#!/bin/bash
# lua.sh TAG UNIT: steps through one of Lua's files
S=/tmp/claude-0/s/828884553907/scratchpad; cd /home/user/wf-inputs/lua/src; rm -f $S/step/s2-$1-$2.log
$S/step/step2 $S/step/s2-$1-$2.txt $S/$1/buster-wf-cc -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $2.c -o /dev/shm/s2-$1-$2.o 2> $S/step/s2-$1-$2.log
