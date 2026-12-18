#!/usr/bin/env bash
# Applies each v3 edit to one real buster tree configured as run.sh configures it and records the observer's counts.
set -euo pipefail
here=$(cd -- "$(dirname -- "$0")" && pwd)
cd "$here/src"
tree=$here/src/_build
export NINJA_STATUS='buster-edge %f/%t '
configure() { cmake -S . -B "$tree" -G 'Ninja Multi-Config' -DCMAKE_BUILD_TYPE= -DCMAKE_CONFIGURATION_TYPES=Release -DCMAKE_DEFAULT_BUILD_TYPE=Release -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DCMAKE_C_COMPILER=$(command -v clang) -DCMAKE_MAKE_PROGRAM=$(command -v ninja) -DCMAKE_C_COMPILER_LAUNCHER= -DBUSTER_HOST_ARCH=native -DBUSTER_DEBUG_INFO=$1 -DBUSTER_LINKER=lld -DBUSTER_PARALLEL_CODEGEN=auto > "$here/configure.log" 2>&1; }
b() { ninja -C "$tree" -f build-Release.ninja -j 4 -v compiler > "$here/$1.log" 2>&1; "$here/observe" inspect "$here/$1.log" | grep -v _output | tr '\n' ' ' > "$here/$1.tsv"; echo "$1: $(cat "$here/$1.tsv") sha=$(sha256sum < "$tree/Release/compiler" | cut -c1-12)"; }
probe() { cp "$1" "$here/orig"; printf '\n#ifndef BUSTER_BUILD_SCENARIO_V3_PROBE\n#define BUSTER_BUILD_SCENARIO_V3_PROBE\n__attribute__((used)) static const char buster_build_scenario_v3_probe[] = "%s";\n#endif\n' "marker-$2" >> "$1"; b "$2"; grep -aFq "marker-$2" "$tree/Release/compiler" && echo "  marker found"; grep -F '.c.o' "$here/$2.log" | grep -o '[a-z_]*\.c\.o' | sort | uniq -c | tr '\n' ' '; echo; cp "$here/orig" "$1"; b "$2-restored"; }
configure 0
b baseline
b noop
probe src/buster/compiler/floors_benchmark.c leaf
probe src/buster/compiler/host_isa.h shared-header
probe src/buster/compiler/import_test.c unit-private
probe src/buster/compiler/test_process.c unit-shared
cp cmake/BusterStartOrder.txt "$here/orig"
awk '$0 == "main.c lane_threads_report" { first++; print "main.c arena_limits_fix"; next } $0 == "main.c arena_limits_fix" { second++; print "main.c lane_threads_report"; next } { print } END { if (first != 1 || second != 1) exit 1 }' "$here/orig" > cmake/BusterStartOrder.txt
b generated-input
awk 'index($0, "/main.c.o(.text.arena_limits_fix ") { first = NR } index($0, "/main.c.o(.text.lane_threads_report ") { second = NR } END { exit !(first && second && first < second) }' "$tree/start-order.ld" && echo "  order swapped"
cp "$here/orig" cmake/BusterStartOrder.txt; b generated-restored
cp "$tree/start-order.ld" "$here/orig.ld"; printf '\nbuster_build_scenario_v3_link = 0x2040;\n' >> "$tree/start-order.ld"
b link-input; nm "$tree/Release/compiler" | grep -E ' [Aa] buster_build_scenario_v3_link$' && echo "  symbol found"
cp "$here/orig.ld" "$tree/start-order.ld"; b link-restored
configure 1; b build-option; readelf -SW "$tree/Release/compiler" | grep -F ' .debug_info ' >/dev/null && echo "  debug info found"
configure 0; b option-restored
"$tree/Release/compiler" --help > /dev/null && echo "help ok"
echo done
