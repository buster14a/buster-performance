#!/bin/bash
# Builds the head (base plus the change, head.patch) after the base's build, under the 9700X's lock, one run.
export EXCLUSIVE_OWNER=claude-4277-s07rqu EXCLUSIVE_TITLE="-S per-form table of AT&T spellings (#4277)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4277
until grep -q '^base ' /home/david/buster-fast-bench/4277-claude/results/build-base.log; do sleep 10; done
cd /home/david/buster-fast-bench/4277-claude/head && ~/buster-fast-bench/exclusive.sh ./build.sh --config Release > /home/david/buster-fast-bench/4277-claude/results/build-head.log 2>&1; echo "head $?" >> /home/david/buster-fast-bench/4277-claude/results/build-head.log
