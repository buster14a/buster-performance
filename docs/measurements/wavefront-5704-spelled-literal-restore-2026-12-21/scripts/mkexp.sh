#!/usr/bin/env bash
# mkexp.sh: the experiment's driver and its arms, copies that differ in the mode word alone; the stock driver under an arm's name.
set -euo pipefail
cd ~/buster-fast-bench/5704-claude
./build.sh exp exp
for m in 00 01 02 04 16 18; do python3 setknob.py cc-exp cc-m$m $((10#$m)); done
cp cc-stock cc-stk
sha256sum cc-stk cc-m??
