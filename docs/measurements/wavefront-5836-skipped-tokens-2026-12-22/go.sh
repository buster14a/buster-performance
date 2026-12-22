#!/bin/bash
# go.sh ROUNDS ARMS...: one hold
cd ~/buster-fast-bench/5836-claude && EXCLUSIVE_OWNER=claude-5836 EXCLUSIVE_TITLE="Wavefront: refuse skipped tokens (#5836)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5836 ~/buster-fast-bench/exclusive.sh timeout 110 ./stat.sh "$@" 2>stat.err >stat.out; tail -2 stat.err >&2; cat stat.out
