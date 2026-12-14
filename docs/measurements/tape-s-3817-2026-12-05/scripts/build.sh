#!/bin/bash
# Builds the base and the branch (Release), each under the 9700X's lock, one run each.
export EXCLUSIVE_OWNER=claude-3817-S-wvj0l3 EXCLUSIVE_TITLE="tape -S of one C file (#3817 step 2)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3817
cd /home/david/buster-fast-bench/3817-S-claude-wvj0l3/base && ~/buster-fast-bench/exclusive.sh ./build.sh --config Release > /home/david/buster-fast-bench/3817-S-claude-wvj0l3/results/build-base.log 2>&1; echo "base $?"
cd /home/david/buster-fast-bench/3817-S-claude-wvj0l3/branch && ~/buster-fast-bench/exclusive.sh ./build.sh --config Release > /home/david/buster-fast-bench/3817-S-claude-wvj0l3/results/build-branch.log 2>&1; echo "branch $?"
cd /home/david/buster-fast-bench/3817-S-claude-wvj0l3 && ~/buster-fast-bench/exclusive.sh true; echo "done"
