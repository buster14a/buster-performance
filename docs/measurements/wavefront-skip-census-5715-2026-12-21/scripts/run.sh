#!/usr/bin/env bash
# C3 (#5715) skip census: runs the trace buster-wf --census on the four host-independent corpora and writes one
# arm/tokens/hits TSV and one report per corpus into OUT.
# usage: run.sh BUSTER_WF CORPUS CTEST LUA OUT
set -euo pipefail
wf=${1:?usage: run.sh BUSTER_WF CORPUS CTEST LUA OUT}
corpus=${2:?}
ctest=${3:?}
lua=${4:?}
out=${5:?}
mkdir -p "$out"
clang_inc="$corpus/headers/usr/lib/clang/23/include"
sys_inc="$corpus/headers/usr/include"

"$wf" --census --census-skip-tsv "$out/sqlite.tsv" --no-write -w \
    -nostdinc -isystem "$clang_inc" -isystem "$sys_inc" -I"$corpus/sqlite" \
    -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -c "$corpus/sqlite/sqlite3.c" \
    > "$out/sqlite.log"

mapfile -t lua_files < <(find "$lua" -maxdepth 1 -name '*.c' ! -name 'luac.c' | sort)
"$wf" --census --census-skip-tsv "$out/lua.tsv" --no-write -w \
    -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX \
    -nostdinc -isystem "$clang_inc" -isystem "$sys_inc" -c "${lua_files[@]}" \
    > "$out/lua.log"

mapfile -t ctest_files < <(find "$ctest" -maxdepth 1 -name '*.c' | sort)
"$wf" --census --census-skip-tsv "$out/ctest.tsv" --no-write -w \
    -nostdinc -isystem "$clang_inc" -isystem "$sys_inc" -c "${ctest_files[@]}" \
    > "$out/ctest.log"

# The same unique-basename collection wf_gates' musl gate uses: x86_64 subdirectories first, then each subdirectory,
# sorted within each, keeping the first occurrence of each basename.
mapfile -t musl_files < <(python3 - "$corpus/libc/musl/src" <<'PY'
import glob, os, sys
root = sys.argv[1]
seen = set()
for pass_no in (0, 1):
    for sub in sorted(os.listdir(root)):
        d = os.path.join(root, sub)
        if not os.path.isdir(d):
            continue
        d = os.path.join(d, "x86_64") if pass_no == 0 else d
        if not os.path.isdir(d):
            continue
        for f in sorted(os.listdir(d)):
            if f.endswith(".c") and f not in seen:
                seen.add(f)
                print(os.path.join(d, f))
PY
)
"$wf" --census --census-skip-tsv "$out/musl.tsv" --no-write -w \
    -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
    -I"$corpus/libc/musl/arch/x86_64" -I"$corpus/libc/musl/arch/generic" \
    -I"$corpus/musl-generated/obj/src/internal" -I"$corpus/libc/musl/src/include" \
    -I"$corpus/libc/musl/src/internal" -I"$corpus/musl-generated/obj/include" \
    -I"$corpus/libc/musl/include" -c "${musl_files[@]}" \
    > "$out/musl.log"
