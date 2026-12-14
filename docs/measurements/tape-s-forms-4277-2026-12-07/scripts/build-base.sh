#!/bin/bash
# Builds the base (main at ed4b2de1, Release) under the 9700X's lock, one run.
export EXCLUSIVE_OWNER=claude-4277-s07rqu EXCLUSIVE_TITLE="-S per-form table of AT&T spellings (#4277)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4277
cd /home/david/buster-fast-bench/4277-claude/base && ~/buster-fast-bench/exclusive.sh ./build.sh --config Release > /home/david/buster-fast-bench/4277-claude/results/build-base.log 2>&1; echo "base $?" >> /home/david/buster-fast-bench/4277-claude/results/build-base.log
