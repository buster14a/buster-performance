#!/usr/bin/env bash
# T1.1 census (#4967): runs wf_opt_b1_test --t1-list --log-refusals over each corpus and writes OUT/<corpus>.t1.txt.
# Usage: census.sh B1_BINARY INPUTS(fetch-wavefront.sh layout) REPO POLYBENCH OUT
# The container's clang 23.1.8 builtin headers declare _Float16 _Complex in avx512fp16intrin.h and avx512vlfp16intrin.h,
# which the optimizing path's front end refuses (__STDC_NO_COMPLEX__); a shadow copy with that type replaced comes first
# on the include path for RAD and the compiler's own unit (no loop reads those functions).
set -euo pipefail
b1=$1; in=$2; repo=$3; poly=$4; out=$5
C=$in/corpus
shadow=$out/shadow
mkdir -p "$shadow"
RES=$(clang -print-resource-dir)
for h in avx512fp16intrin.h avx512vlfp16intrin.h; do sed 's/_Float16 _Complex/__UINT32_TYPE__/g' "$RES/include/$h" > "$shadow/$h"; done
bash "$(dirname "$0")/lists.sh" "$in" "$out" > /dev/null
grep -v luac.c "$out/lua.list" > "$out/lua33.list"
"$b1" --file "$C/sqlite/sqlite3.c" --t1-list --log-refusals -w -I"$C/sqlite" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION > "$out/sqlite.t1.txt" 2>&1
"$b1" --batch "$out/lua33.list" --t1-list --log-refusals -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX > "$out/lua.t1.txt" 2>&1
"$b1" --batch "$out/musl.list" --t1-list --log-refusals -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
    -I"$C/libc/musl/arch/x86_64" -I"$C/libc/musl/arch/generic" -I"$C/musl-generated/obj/src/internal" \
    -I"$C/libc/musl/src/include" -I"$C/libc/musl/src/internal" -I"$C/musl-generated/obj/include" \
    -I"$C/libc/musl/include" > "$out/musl.t1.txt" 2>&1 || true
# RAD and the compiler's unit: --no-verify, as B1's verifier rejects one function in each that has no loop
# (raddbg's str8_cstring_capped: call signature; main.c's lane_test_cost_lane: leaf flag).
mkdir -p "$in/raddebugger/build"
(cd "$in/raddebugger/build" && "$b1" --no-verify --file ../src/raddbg/raddbg_main.c --t1-list --log-refusals -DBUILD_DEBUG=1 -D_GNU_SOURCE \
    -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' \
    -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local \
    $(pkg-config --cflags freetype2) -isystem "$shadow" -isystem "$RES/include" -isystem /usr/include/x86_64-linux-gnu \
    -isystem /usr/include) > "$out/rad.t1.txt" 2>&1
isa=""
for m in AVX512F AVX512BW AVX512VL AVX512DQ AVX512CD AVX512VBMI AVX512VBMI2 AVX512VPOPCNTDQ AVX512BITALG AVX512VNNI GFNI \
         VAES AES BMI BMI2 LZCNT POPCNT AVX2 AVX FMA SSSE3 SSE4_1 SSE4_2 XSAVE PCLMUL VPCLMULQDQ F16C; do
    isa="$isa -D__${m}__=1"
done
(cd "$repo" && "$b1" --no-verify --file src/buster/compiler/main.c --t1-list --log-refusals -w -isystem "$shadow" -Isrc -Itools/wavefront $isa) \
    > "$out/self.t1.txt" 2>&1
(cd "$repo/tests/wavefront/opt_bench" && "$b1" --file track2_plain.c --t1-list --log-refusals && "$b1" --file track2_legality.c --t1-list --log-refusals) \
    > "$out/t2.t1.txt" 2>&1
: > "$out/poly.t1.txt"
for f in $(find "$poly" -name '*.c' -not -path '*/utilities/*' | sort); do
    for ty in -DDATA_TYPE_IS_DOUBLE -DDATA_TYPE_IS_FLOAT; do
        "$b1" --file "$f" --t1-list --log-refusals -w -I"$poly/utilities" -I"$(dirname "$f")" "$ty" >> "$out/poly.t1.txt" 2>&1
    done
done
for c in sqlite lua musl rad self t2 poly; do
    printf '%s\t' "$c"
    { grep -h '^t1-sum' "$out/$c.t1.txt" || true; } | awk -F'\t' '{n[$4]++} END {printf "fast=%d single=%d effect=%d bound=%d stride=%d unit=%d\n", n["fast"], n["single"], n["effect"], n["bound"], n["stride"], n["unit"]}'
done
