#!/bin/bash
# bref.sh REF NAME: build REF into bin/NAME through a worktree of its own
W=/tmp/claude-0/s/145364029889/scratchpad/w; r=$1; n=$2; t=$W/../wt-$n
if [ -d $t ]; then git -C $t checkout -q --detach $r; else git -C /home/user/buster worktree add -q --detach $t $r; fi
/home/user/buster/research/wf0c-next/tools/build.sh $t $W/bin/$n ${3:-cc}
