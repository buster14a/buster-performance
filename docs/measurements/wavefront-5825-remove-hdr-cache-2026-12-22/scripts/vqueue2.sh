W=$HOME/buster-fast-bench/5825-claude; cd $W; while ! grep -qE 'QUEUE-DONE|FAILED' queue.log; do sleep 2; done
export EXCLUSIVE_OWNER=claude-5825 EXCLUSIVE_TITLE="Remove Wavefront's --hdr-cache (#5825): build" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5825
~/buster-fast-bench/exclusive.sh timeout 170 bash vbuild2.sh $W > vbuild.log 2>&1 || { echo VDONE-FAILED; exit 1; }
bash vpair.sh $W lua33 21 v1 base head P E PE; bash vpair.sh $W lua33 15 pads base-p0 head-p0 base-p1040 head-p1040 base-p2096 head-p2096 base-p3136 head-p3136
bash vpair.sh $W lua33 21 v2 base head P E PE; bash vpair.sh $W musl1336 11 v1 base head P E PE; bash vpair.sh $W sqlite3 21 v1 base head P E PE; echo VDONE
