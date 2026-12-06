#!/bin/bash
# m18.sh: the candidates head to head, 16 rounds: revert, main, cand3 (the step census by tables), cand11 and cand12
# (the window scan; cand12 with the marks in the names list).
cd $HOME/buster-fast-bench/3743-claude-homes-cost
scripts/sweep.sh m18 16 revert main cand3 cand11 cand12
echo m18-done
