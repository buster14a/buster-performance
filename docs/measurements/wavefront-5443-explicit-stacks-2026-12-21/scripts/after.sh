#!/usr/bin/env bash
# Wait for run.sh's pair to finish, then the musl runs. usage: after.sh OUTDIR
W=$HOME/buster-fast-bench/5443-claude
while ! grep -q RUN-DONE $W/run1.log; do sleep 20; done
$W/musl.sh $W/$1
echo AFTER-DONE
