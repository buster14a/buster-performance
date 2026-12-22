#!/bin/bash
D=$HOME/buster-fast-bench/5843-claude; cd $D
export EXCLUSIVE_OWNER=claude-5843 EXCLUSIVE_TITLE="buster-ld --incremental's slack (#5843)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5843
hold() { ~/buster-fast-bench/exclusive.sh "$@"; }
for s in small synth_o synth_g synthcpp_o synthcpp_g; do hold timeout -k 5 300 scripts/prep.sh $s || echo "FAILED $s"; done
hold timeout -k 5 600 bash -c 'cd tree && ./build.sh --config Release' || echo "FAILED self"
mkdir -p inputs/buster_self
(cd tree/build/cmake/native && for o in $(ninja -t commands -f build-Release.ninja compiler 2>/dev/null | grep -o '[^ ]*\.o' | sort -u); do [ -f "$o" ] && cp "$o" $D/inputs/buster_self/$(echo $o | tr / _); done)
mkdir -p bin/copies; for c in 0 1 2 3; do for a in base head; do cp bin/buster-ld-$a bin/copies/buster-ld-$a-$c; done; done
python3 scripts/lists.py; clang -O2 -o bin/linkbench scripts/linkbench.c
echo PREP DONE
