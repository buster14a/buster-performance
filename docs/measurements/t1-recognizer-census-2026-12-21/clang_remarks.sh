#!/usr/bin/env bash
# clang 23's cross-check for the T1.1 census (#4967): counts the loop vectorizer's "cannot prove it is safe to reorder
# floating-point operations" remarks per corpus, at -O3 -march=znver5, and lists their locations.
set -uo pipefail
# Usage: clang_remarks.sh INPUTS REPO POLYBENCH OUT (OUT holds lists.sh's lua33.list and musl.list)
in=$1; repo=$2; poly=$3; out=$4
C=$in/corpus
pat='cannot prove it is safe to reorder floating-point operations'
run() { # label dir args...
  local label=$1 dir=$2; shift 2
  (cd "$dir" && clang -O3 -march=znver5 -Rpass-analysis=loop-vectorize -w -c -o /dev/null "$@" 2>&1) | grep "$pat" | sed 's/: remark:.*//' >> "$out/clang.$label.txt"
}
for l in sqlite lua musl rad self t2 poly; do : > "$out/clang.$l.txt"; done
run sqlite "$C/sqlite" -I"$C/sqlite" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION sqlite3.c
while read -r f; do run lua "$in/lua/src" -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX "$f"; done < "$out/lua33.list"
M="-std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include"
xargs -P 4 -I{} sh -c "cd /tmp && clang -O3 -march=znver5 -Rpass-analysis=loop-vectorize -w -c -o /dev/null $M {} 2>&1 | grep '$pat' | sed 's/: remark:.*//'" < "$out/musl.list" >> "$out/clang.musl.txt"
RES=$(clang -print-resource-dir)
run rad "$in/raddebugger/build" -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local $(pkg-config --cflags freetype2) -isystem "$RES/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include ../src/raddbg/raddbg_main.c
run self "$repo" -Isrc -Itools/wavefront src/buster/compiler/main.c
run self "$repo" -Isrc -Itools/wavefront tools/wavefront/wf_driver.c
run t2 "$repo/tests/wavefront/opt_bench" track2_plain.c
run t2 "$repo/tests/wavefront/opt_bench" track2_legality.c
for f in $(find "$poly" -name '*.c' -not -path '*/utilities/*' | sort); do
    for ty in -DDATA_TYPE_IS_DOUBLE -DDATA_TYPE_IS_FLOAT; do
        run poly "$(dirname "$f")" -I"$poly/utilities" "$ty" "$f"
    done
done
for l in sqlite lua musl rad self t2 poly; do printf '%s\t%s\n' "$l" "$(wc -l < "$out/clang.$l.txt")"; done
