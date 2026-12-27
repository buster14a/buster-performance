#!/usr/bin/env bash
# Whole-core startup, faults, exit, and real native batch baseline/comparison on benchpress CPU 2 (#5349).
# Usage: cw_5349.sh TAG BIN_PATH
set -euo pipefail
TAG=$1
CC=$2
W=$HOME/buster-fast-bench/5349-agy
OUT=/dev/shm/wf5349-cw-$TAG
RES=$W/raw/cw-$TAG
mkdir -p "$OUT" "$RES"
trap 'rm -rf "$OUT"' EXIT

SP=$W/bin/spawnn
KB=$W/bin/kbucket
EX=$W/bin/exit0
INP=$W/wf-inputs

# Verify CPU 2 & lock
test "${BUSTER_9700X_HELD:-0}" = 1
test "$(cat /sys/devices/system/cpu/cpu2/topology/thread_siblings_list)" = 2

echo "=== HOST STATUS START ==="
date -u +%FT%TZ
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head
cat /proc/loadavg
sha256sum "$CC" "$SP" "$EX"

EV="cycles:u,cycles:k,instructions:u,instructions:k,page-faults"

# Prepare corpus file lists
mapfile -t LUA_FILES < <(find "$INP/lua/src" -maxdepth 1 -name '*.c' ! -name 'luac.c' | sort)
mapfile -t CTEST_FILES < <(find "$INP/c-testsuite/tests/single-exec" -maxdepth 1 -name '*.c' | sort)
# Exact musl x86_64 list via wf_bench? Let's extract exact musl files using python or list built locally!
mapfile -t MUSL_FILES < "$W/inputs/musl_files.txt"

measure_one() {
    local name=$1
    local n=$2
    local reps=$3
    local do_prof=$4
    shift 4
    local cmd=("$@")
    # Warmup once
    "${cmd[@]}" >/dev/null
    # Whole-core perf stat (includes startup + faults + exit_mm teardown!)
    perf stat -a -C 2 -x, -r "$reps" -e "$EV" -o "$RES/${name}.stat.csv" -- taskset -c 2 "$SP" "$n" "${cmd[@]}"
    echo "$n" > "$RES/${name}.runs"
    if [ "$do_prof" = 1 ]; then
        perf record -q -B -N --no-buildid-mmap -a -C 2 -e cycles -c 100003 -g -o "$OUT/${name}.data" -- taskset -c 2 "$SP" "$n" "${cmd[@]}"
        perf script -i "$OUT/${name}.data" -F comm,ip,sym 2>/dev/null | "$KB" ALL > "$RES/${name}.buckets.tsv"
        rm -f "$OUT/${name}.data"
    fi
}

# 1. Pure startup + exit floor (only on base)
if [ "$TAG" = base ]; then
    measure_one exit0 200 5 1 "$EX"
fi

# 2. Single-TU cold compiles: intx, hello, lvm.c, dense_msat, dense_hdr
measure_one intx 100 5 1 "$CC" -c "$W/inputs/intx.c" -o "$OUT/intx.o"
measure_one hello 50 5 1 "$CC" -c "$W/inputs/hello.c" -o "$OUT/hello.o"
measure_one lvm 15 5 1 "$CC" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "$INP/lua/src/lvm.c" -o "$OUT/lvm.o"
measure_one dense_msat 15 5 1 "$CC" -c "-I$W/inputs" "$W/inputs/dense_msat.c" -o "$OUT/dense_msat.o"
measure_one dense_hdr 15 5 1 "$CC" -c "-I$W/inputs" "$W/inputs/dense_hdr.c" -o "$OUT/dense_hdr.o"

# 3. Real native batches (one process compiles all units in directory)
mkdir -p "$OUT/lua_b" "$OUT/ctest_b" "$OUT/musl_b"
(cd "$OUT/lua_b" && measure_one lua_batch 5 5 1 "$CC" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}")
(cd "$OUT/ctest_b" && measure_one ctest_batch 10 5 1 "$CC" -w -c "${CTEST_FILES[@]}")
(cd "$OUT/musl_b" && measure_one musl_batch 3 5 1 "$CC" -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
  "-I$INP/corpus/libc/musl/arch/x86_64" "-I$INP/corpus/libc/musl/arch/generic" \
  "-I$INP/corpus/musl-generated/obj/src/internal" "-I$INP/corpus/libc/musl/src/include" \
  "-I$INP/corpus/libc/musl/src/internal" "-I$INP/corpus/musl-generated/obj/include" \
  "-I$INP/corpus/libc/musl/include" -c "${MUSL_FILES[@]}")

echo "=== HOST STATUS END ==="
date -u +%FT%TZ
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head
cat /proc/loadavg
