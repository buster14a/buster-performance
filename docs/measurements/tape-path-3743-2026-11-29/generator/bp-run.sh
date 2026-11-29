#!/bin/bash
# run.sh TAG: build the harness from src/ with the staged clang for znver5 and measure the generator on sqlite3's
# stream: 31 compiles in a process on CPU 2 with counters, then a perf profile of 200 compiles. Each step a hold.
cd "$(dirname "$0")"
tag=${1:-run}
clang=$(ls -d ~/.cache/buster/benchpress-clang/*/bin | head -1)/clang
mkdir -p results bin
./lock.sh "build $tag" $clang -O3 -g -march=znver5 -Isrc -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Wno-unused-function gen_main.c -o bin/gen-$tag > results/$tag-build.log 2>&1 || { echo build failed; tail -5 results/$tag-build.log; exit 1; }
./lock.sh "counters $tag" taskset -c 2 bin/gen-$tag sqlite3.i -o /dev/shm/3743-gen-$tag.o --repeat 31 --counters > results/$tag-counters.log 2>&1
./lock.sh "counters $tag again" taskset -c 2 bin/gen-$tag sqlite3.i -o /dev/shm/3743-gen-$tag.o --repeat 31 --counters >> results/$tag-counters.log 2>&1
./lock.sh "profile $tag" taskset -c 2 perf record -q -e cycles:u -c 100003 -o results/$tag-perf.data bin/gen-$tag sqlite3.i --repeat 200 --quiet > results/$tag-profile.log 2>&1
perf report -i results/$tag-perf.data --stdio --no-children --sort symbol --percent-limit 0.7 2>/dev/null | grep -v "^#" | grep -v "^$" | head -60 > results/$tag-profile.txt
./lock.sh "branch misses $tag" taskset -c 2 perf record -q -e branch-misses:u -c 1009 -o results/$tag-miss.data bin/gen-$tag sqlite3.i --repeat 100 --quiet > results/$tag-miss.log 2>&1
perf report -i results/$tag-miss.data --stdio --no-children --sort symbol --percent-limit 0.7 2>/dev/null | grep -v "^#" | grep -v "^$" | head -40 > results/$tag-miss.txt
perf report -i results/$tag-miss.data --stdio --no-children --sort srcline --percent-limit 0.8 2>/dev/null | grep -v "^#" | grep -v "^$" | head -60 > results/$tag-miss-lines.txt
rm -f /dev/shm/3743-gen-$tag.o
touch results/$tag.done
