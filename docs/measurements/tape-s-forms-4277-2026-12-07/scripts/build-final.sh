#!/bin/bash
# Builds the final head (base plus head-final.patch: the PR's commits, the forms table baked and built bytes stored from registers, #4277) under the 9700X's
# lock, one run.
export EXCLUSIVE_OWNER=claude-4277-s07rqu EXCLUSIVE_TITLE="-S per-form table of AT&T spellings (#4277)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4277
B=/home/david/buster-fast-bench/4277-claude
cd $B/final && ~/buster-fast-bench/exclusive.sh ./build.sh --config Release > $B/results/build-final.log 2>&1; echo "final $?" >> $B/results/build-final.log
