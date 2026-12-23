#!/bin/bash
# unpinned.sh: lists/INPUT.h3.list and .h4.list, the one-thread configurations of h1 and h2 on any CPU, and their queue
cd ~/buster-fast-bench/5842b-claude
for h in 1 2; do for f in lists/*.h$h.list; do n=$(basename $f .h$h.list); awk -F'\t' -v OFS='\t' '$1 ~ /_1t$/ { sub(/_1t$/, "_1u", $1); $2 = "all"; print }' $f > lists/$n.h$((h + 2)).list; done; done
for h in 3 4; do for r in "synth_o 40 20" "synthcpp_o 45 20" "buster_self 30 20" "synth_g 30 20" "synthcpp_g 15 30" "hello_pie 121 15" "hello_static 121 15" "sqlite_o 121 15" "sqlite_g 101 15" "raddbg 101 15"; do set -- $r; echo "time $1 $h warm $2 $3"; done; done > queue/q3
wc -l queue/q3; wc -l < lists/synth_o.h3.list; cut -f1,2 lists/synth_o.h4.list | tr '\t\n' ' ,'
