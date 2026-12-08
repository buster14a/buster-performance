#!/bin/bash
# all.sh: the three builds of main 14a44cc8, one after another (each step a hold of the lock): b, main; h, the
# layout's values (h.patch); g, h with the names' values by a gather (g.patch).
cd ~/buster-fast-bench/4482-claude || exit 1
C=14a44cc8909b5aac9c6e156a1088d378974821e8
./mkr.sh b $C
./mkr.sh h $C h.patch
./mkr.sh g $C g.patch
echo done > rf/all.status
