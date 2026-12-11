#!/bin/bash
# g2-cand.sh: build the candidate db314d2de and run G2 beside main 4ec7c5080 and the shuffles cb5d2d9cd and bcf6fb534.
S=/tmp/claude-0/s/808716178339/scratchpad
E="EXCLUSIVE_OWNER=claude-4252 EXCLUSIVE_TITLE='G2 attribution of the #4243 slice' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4243"
c=db314d2de
timeout 600 tailscale ssh david@benchpress "D=~/buster-fast-bench/4252-claude/g2-$c; rm -rf \$D; mkdir -p \$D && tar -x -C \$D && ls \$D | wc -l" < $S/cand.tar
timeout 1500 tailscale ssh david@benchpress "cd ~/buster-fast-bench/4252-claude; $E ~/buster-fast-bench/exclusive.sh bash zen5-build.sh \$PWD/g2-$c > g2-$c.zen5.log 2>&1; echo build $c \$?; cp g2-$c/build/compiler g2-land/$c"
timeout 2400 tailscale ssh david@benchpress "cd ~/buster-fast-bench/4252-claude; $E ~/buster-fast-bench/exclusive.sh bash g2-land/g2.sh \$PWD/g2-land 4ec7c5080 cb5d2d9cd bcf6fb534 $c"
echo g2 done
