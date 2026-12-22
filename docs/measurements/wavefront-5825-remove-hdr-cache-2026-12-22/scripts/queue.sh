W=$HOME/buster-fast-bench/5825-claude; cd $W
export EXCLUSIVE_OWNER=claude-5825 EXCLUSIVE_TITLE="Remove Wavefront's --hdr-cache (#5825): build" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5825
~/buster-fast-bench/exclusive.sh timeout 110 bash build.sh $W > build.log 2>&1 || { echo BUILD-FAILED; exit 1; }
bash pair.sh $W 1; bash pair.sh $W 2; echo QUEUE-DONE
