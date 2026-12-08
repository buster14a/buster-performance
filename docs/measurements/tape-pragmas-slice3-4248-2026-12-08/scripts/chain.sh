#!/bin/bash
# chain.sh: after g2-cw.sh (pid 3855901) exits, run g2-final.sh and then g1-cw.sh, each taking the lock per run.
cd $HOME/buster-fast-bench/4248-claude-1nkt0q
while kill -0 3855901 2> /dev/null; do sleep 20; done
echo "g2-cw ended $(date -Is)"
./g2-final.sh b98572ccb180c88cf44c10dfa3e06fec380dcf9c 1fd4ce608d01624f512bdc46e1373d82b55a6bed > g2-final.out 2>&1
echo "g2-final ended $(date -Is)"
./g1-cw.sh > g1-cw.out 2>&1
echo "g1 ended $(date -Is)"
