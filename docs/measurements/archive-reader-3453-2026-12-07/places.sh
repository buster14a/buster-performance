#!/bin/bash
# places.sh: the gate at each of the four placements of import_benchmark.c's code, three rounds each.
cd ~/buster-fast-bench/3453-index-claude-fable/arch || exit 1
for s in 64 448 1024 2560; do ./gate.sh p$s 1 3 s$s lists an3; done
echo done > places.status
