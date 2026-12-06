#!/bin/bash
s=$HOME/buster-fast-bench/3743-claude-homes-cost/scripts
while ! grep -q m6-done m6.log; do sleep 10; done
$s/profile.sh revert-instr instructions:u revert
$s/profile.sh nohomes-instr instructions:u nohomes
$s/profile.sh revert-cycles cycles:u revert
$s/profile.sh nohomes-cycles cycles:u nohomes
echo m5b-done
