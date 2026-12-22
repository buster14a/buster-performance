#!/bin/bash
# run4.sh: buster_self on one lane again, twice, with all eight binaries writing one output file: a file each keeps its
# pages' places, and what they cost, for the whole hold.
cd ~/buster-fast-bench/5987-claude
export EXCLUSIVE_OWNER=claude-5987 EXCLUSIVE_TITLE="Linker: FDEs that ld.lld -r orphans (#5987)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5998
sed -E 's#/dev/shm/5987-claude/[a-z]+[0-9]+\.out#/dev/shm/5987-claude/shared.out#' lists/buster_self.1t.list > lists/buster_self.shared.list
for h in 1 2; do ~/buster-fast-bench/exclusive.sh timeout -k 5 115 scripts/hold.sh buster_self shared 300 8 > logs/4.$h.log 2>&1; echo "shared $h $?"; mkdir -p shared$h; mv results/*.shared.* shared$h/; sleep 2; done
echo finished
