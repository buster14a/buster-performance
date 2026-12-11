#!/bin/bash
# g2-pre.sh: build 9e0cc965c (the transparent slice before the rebase, with both fixes) and run G2 beside a68a069fd
# (its base before the rebase) and 522e9e7e5 (the slice before the fixes).
S=/tmp/claude-0/s/808716178339/scratchpad
E="EXCLUSIVE_OWNER=claude-4252 EXCLUSIVE_TITLE='G2 attribution of the #4243 slice' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4243"
c=9e0cc965c
timeout 600 tailscale ssh david@benchpress "D=~/buster-fast-bench/4252-claude/g2-$c; rm -rf \$D; mkdir -p \$D && tar -x -C \$D && ls \$D | wc -l" < $S/pre.tar
timeout 1500 tailscale ssh david@benchpress "cd ~/buster-fast-bench/4252-claude; $E ~/buster-fast-bench/exclusive.sh bash zen5-build.sh \$PWD/g2-$c > g2-$c.zen5.log 2>&1; echo build $c \$?; cp g2-$c/build/compiler g2-land/$c"
timeout 2400 tailscale ssh david@benchpress "cd ~/buster-fast-bench/4252-claude; $E ~/buster-fast-bench/exclusive.sh bash g2-land/g2.sh \$PWD/g2-land a68a069fd 522e9e7e5 $c"
echo g2 done
