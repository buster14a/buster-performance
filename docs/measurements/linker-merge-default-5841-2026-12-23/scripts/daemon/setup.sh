#!/bin/bash
cd ~/buster-fast-bench/6108-claude; clang -O2 -o scripts/edits3 scripts/edits3.c; bash scripts/lines.sh $PWD/lines
for i in synth_o buster_self synthcpp_g; do nice python3 scripts/mk.py lines/line-$i v/$i; done
