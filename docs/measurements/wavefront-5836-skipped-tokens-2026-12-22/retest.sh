#!/bin/bash
# retest.sh: once the eight pads are done, musl alone at pad 1056 with three times the rounds, twice
cd ~/buster-fast-bench/5836-claude; while pgrep -f "[b]ash ./gopair.sh" > /dev/null; do sleep 3; done
for k in 1 2; do EXCLUSIVE_OWNER=claude-5836 EXCLUSIVE_TITLE="Wavefront: refuse skipped tokens (#5836)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5836 LOADS=musl RAW=-re$k ~/buster-fast-bench/exclusive.sh timeout 118 ./pairx.sh 60 4 1056; echo "retest $k exit $?"; done > re.out 2> re.err; echo done >> re.out
