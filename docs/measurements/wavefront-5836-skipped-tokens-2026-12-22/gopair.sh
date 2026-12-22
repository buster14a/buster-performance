#!/bin/bash
cd ~/buster-fast-bench/5836-claude && for p in "$@"; do EXCLUSIVE_OWNER=claude-5836 EXCLUSIVE_TITLE="Wavefront: refuse skipped tokens (#5836)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5836 ~/buster-fast-bench/exclusive.sh timeout 118 ./pair.sh 21 4 $p; echo "hold p$p exit $?"; done > pair.out 2> pair.err; echo done >> pair.out
