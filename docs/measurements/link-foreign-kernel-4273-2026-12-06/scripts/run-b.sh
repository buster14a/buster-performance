#!/bin/bash
cd ~/buster-fast-bench/4273-opencode
scripts/build-variant.sh head-ab ab.patch
[ -x bin/compiler-head-ab ] && scripts/queue.sh queue-b.txt "PR B timing"
