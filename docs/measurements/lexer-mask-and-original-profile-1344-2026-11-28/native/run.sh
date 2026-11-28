#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
root=$PWD
lock=$HOME/buster-fast-bench/exclusive.sh
export EXCLUSIVE_OWNER=codex-1344-historical EXCLUSIVE_TITLE="Attribute instructions in the original Tier 1 lexer on its frozen corpus" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/1344
export BUSTER_HOST_ARCH=native BUSTER_DEBUG_INFO=0 BUSTER_SANITIZER=none BUSTER_FUZZ_AVAILABLE=0
mkdir -p source receipts
tar xf source.tar.gz -C source
cd source
"$lock" timeout 600 ./build.sh > "$root/receipts/build.log" 2>&1
./build.sh print-compile-flags > "$root/receipts/flags.argv"
mapfile -d '' raw < "$root/receipts/flags.argv"
flags=()
for f in "${raw[@]}"; do case "$f" in -O3|-Wall|-Werror) ;; *) flags+=("$f");; esac; done
"$lock" timeout 120 taskset -c 2 build/compiler --lanes 1 "${flags[@]}" --tier1 --tier1-report -c src/buster/compiler/c_lexer_benchmark.c -o "$root/lexer.o" > "$root/receipts/compile.log" 2>&1
cd "$root"
clang=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
printf '%s\n' 'int run_c_lexer_benchmark(int,char**);' 'int main(int n,char**v){return run_c_lexer_benchmark(n,v);}' > entry.c
"$lock" timeout 30 "$clang" -no-pie entry.c lexer.o -o benchmark
"$lock" timeout 120 taskset -c 2 ./benchmark source/src > receipts/interleaved.out
grep -q '786 files, 41529578 bytes' receipts/interleaved.out
grep -q 'corpus: 0 files differ' receipts/interleaved.out
objcopy --redefine-sym c_tokenize=historical_tokenize lexer.o named.o
objcopy --globalize-symbol=historical_tokenize named.o profile.o
nm profile.o | grep -E '[[:space:]]T historical_tokenize$'
"$lock" timeout 90 "$clang" -O2 -march=native -Isource/src -no-pie history-driver.c profile.o -o history-driver
mkfifo -m 600 perf-control perf-ack
"$lock" timeout 120 taskset -c 2 perf record -q -D -1 --control=fifo:perf-control,perf-ack -e instructions:u -c 200003 -o receipts/instructions.data -- ./history-driver source/src perf-control perf-ack > receipts/profile.out 2> receipts/profile.log
perf report -i receipts/instructions.data --stdio --no-children --percent-limit 0 -n --show-total-period > receipts/symbols.txt
perf script -i receipts/instructions.data -F ip,period,sym,dso > receipts/samples.txt
objdump -d -Mintel --no-show-raw-insn history-driver > receipts/assembly.txt
for sym in historical_tokenize tokenize_c scan_lines; do perf annotate -i receipts/instructions.data --stdio --symbol "$sym" > "receipts/annotate-$sym.txt" || :; done
