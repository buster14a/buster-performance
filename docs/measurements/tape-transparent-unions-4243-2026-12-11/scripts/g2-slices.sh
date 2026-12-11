#!/bin/bash
# g2-slices.sh MAIN P18 P19 P20: build P18 and P19 (MAIN and P20 are built already in g2-land) and run G2 of all four.
M=$1; A=$2; B=$3; H=$4
S=/tmp/claude-0/s/808716178339/scratchpad
E="EXCLUSIVE_OWNER=claude-4252 EXCLUSIVE_TITLE='G2 of the #3817/#4243 slices' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3817"
for t in p18:$A p19:$B; do
  n=${t%%:*}; c=${t#*:}
  timeout 600 tailscale ssh david@benchpress "D=~/buster-fast-bench/4252-claude/g2-$c; rm -rf \$D; mkdir -p \$D && tar -x -C \$D && ls \$D | wc -l" < $S/$n.tar
  timeout 1500 tailscale ssh david@benchpress "cd ~/buster-fast-bench/4252-claude; $E ~/buster-fast-bench/exclusive.sh bash zen5-build.sh \$PWD/g2-$c > g2-$c.zen5.log 2>&1; echo build $c \$?; cp g2-$c/build/compiler g2-land/$c"
done
timeout 2400 tailscale ssh david@benchpress "cd ~/buster-fast-bench/4252-claude; $E ~/buster-fast-bench/exclusive.sh bash g2-land/g2.sh \$PWD/g2-land $M $A $B $H"
echo g2 done
