#!/usr/bin/env bash
# queue7.sh: the raddbg profile of the batched decode again (queue5 ran it after 5673-claude removed the RAD checkout it read).
cd ~/buster-fast-bench/5704-claude
./lock.sh ./profile2.sh raddbg 200 m32 400009 || echo "profile failed"
echo "queue7 done"
