#!/bin/bash
cd ~/buster-fast-bench/5861-claude/exact
EXCLUSIVE_OWNER=claude-5861 EXCLUSIVE_TITLE="Wavefront: aligned on functions (#5861)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5888 ~/buster-fast-bench/exclusive.sh timeout -k 5 115 ./ct.sh > ct.log 2>&1; echo "exit $?" >> ct.log; echo done > done
