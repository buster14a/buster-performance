#!/bin/bash
# pgo.sh TAG: a diagnostic, not a deliverable: the harness built with an instrumented profile of this same stream
# (-fprofile-generate, one compile, -fprofile-use) and measured as run.sh's counters step; how much of the cycles is
# the placement and inlining a profile fixes. Each step a hold.
cd "$(dirname "$0")"
tag=${1:-pgo}
clang=$(ls -d ~/.cache/buster/benchpress-clang/*/bin | head -1)/clang
flags="-O3 -g -march=znver5 -Isrc -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Wno-unused-function"
mkdir -p results bin
rm -rf results/$tag-raw; mkdir -p results/$tag-raw
./lock.sh "pgo build $tag" $clang $flags -fprofile-generate=results/$tag-raw gen_main.c -o bin/gen-$tag-gen > results/$tag-build.log 2>&1 || { echo build failed; tail -5 results/$tag-build.log; exit 1; }
./lock.sh "pgo train $tag" taskset -c 2 bin/gen-$tag-gen sqlite3.i -o /dev/shm/3743-gen-$tag.o --repeat 3 --quiet > results/$tag-train.log 2>&1
llvm-profdata merge -o results/$tag.profdata results/$tag-raw > results/$tag-merge.log 2>&1 || { echo merge failed; tail -3 results/$tag-merge.log; exit 1; }
./lock.sh "pgo use $tag" $clang $flags -fprofile-use=results/$tag.profdata gen_main.c -o bin/gen-$tag >> results/$tag-build.log 2>&1 || { echo build failed; tail -5 results/$tag-build.log; exit 1; }
./lock.sh "counters $tag" taskset -c 2 bin/gen-$tag sqlite3.i -o /dev/shm/3743-gen-$tag.o --repeat 31 --counters > results/$tag-counters.log 2>&1
./lock.sh "counters $tag again" taskset -c 2 bin/gen-$tag sqlite3.i -o /dev/shm/3743-gen-$tag.o --repeat 31 --counters >> results/$tag-counters.log 2>&1
rm -f /dev/shm/3743-gen-$tag.o
touch results/$tag.done
