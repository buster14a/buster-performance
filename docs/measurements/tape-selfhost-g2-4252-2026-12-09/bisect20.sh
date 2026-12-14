#!/bin/bash
# bisect20.sh: zen5 builds of main before #4645 (4e30f2255, in wt-main) and the branch's #4589 merge (a8555987a, in wt-trial4645), into bin20/.
L=/home/user/buster/build/selfhost-4252
B=/home/user/buster/build
cd $B/wt-main && git checkout -q --detach 4e30f2255 && bash $L/zen5-build.sh $B/wt-main > $L/bisect-main4e30.out 2>&1; r=$?; echo "main4e30 build=$r $(date +%T)"; [ $r = 0 ] && cp $B/wt-main/build/compiler $L/bin20/main4e30
cd $B/wt-trial4645 && git checkout -q --detach a8555987a && bash $L/zen5-build.sh $B/wt-trial4645 > $L/bisect-merge4e30.out 2>&1; r=$?; echo "merge4e30 build=$r $(date +%T)"; [ $r = 0 ] && cp $B/wt-trial4645/build/compiler $L/bin20/merge4e30
cd $B/wt-trial4645 && git checkout -q --detach 798647480 && echo "trial back at $(git log --oneline -1)"
echo "bisect done"
