#!/bin/bash
s=$HOME/buster-fast-bench/3743-claude-homes-cost/scripts
while ! grep -q m5b-done m5b.log; do sleep 10; done
$s/profile.sh cand3-cycles cycles:u cand3 tape_cc_census
echo m7-done
