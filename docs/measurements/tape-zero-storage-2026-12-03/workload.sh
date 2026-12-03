#!/usr/bin/env bash
set -euo pipefail
d=$(cd "$(dirname "$0")" && pwd)
bin=$1; name=$2; out=$3
corpus=${BUSTER_FROZEN_CORPUS:-/tmp/buster-overnight-check/corpus}; musl="$corpus/libc/musl"
common=(--lanes 1 --predefines "$corpus/provenance/gnu17-pinned-predefines.txt" --target=x86_64-linux-gnu -march=znver5)
if [[ $name == pthread ]]; then
    opts=(-std=c99 -ffreestanding -nostdinc)
    for inc in "$musl/arch/x86_64" "$musl/arch/generic" "$corpus/musl-generated/obj/src/internal" "$musl/src/include" "$musl/src/internal" "$corpus/musl-generated/obj/include" "$musl/include"; do opts+=(-I "$inc"); done
    src="$musl/src/thread/pthread_key_create.c"
else
    opts=(-std=gnu17 -nostdinc -isystem "$corpus/headers/usr/lib/clang/23/include" -isystem "$corpus/headers/usr/local/include" -isystem "$corpus/headers/usr/include")
    case $name in
        sqlite) src="$corpus/sqlite/sqlite3.c"; opts+=(-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$corpus/sqlite");;
        zero|last|tentative|middle)
            src="$d/workspace.c"
            case $name in zero) style=0;; last) style=1;; tentative) style=2;; middle) style=3;; esac
            opts+=(-DSTYLE="$style");;
    esac
fi
if [[ -n ${NOBITS_EXEC:-} ]]; then exec "$NOBITS_EXEC" "$bin" "${common[@]}" "${opts[@]}" --tape -c "$src" -o "$out"; fi
exec "$bin" "${common[@]}" "${opts[@]}" --tape -c "$src" -o "$out"
