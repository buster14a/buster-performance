#!/bin/bash
# Builds the baked head (base plus head-bake.patch: the PR's commit and the forms table baked, #4277) under the 9700X's
# lock, one run.
export EXCLUSIVE_OWNER=claude-4277-s07rqu EXCLUSIVE_TITLE="-S per-form table of AT&T spellings (#4277)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4277
B=/home/david/buster-fast-bench/4277-claude
cd $B/baked && ~/buster-fast-bench/exclusive.sh ./build.sh --config Release > $B/results/build-baked.log 2>&1; echo "baked $?" >> $B/results/build-baked.log
