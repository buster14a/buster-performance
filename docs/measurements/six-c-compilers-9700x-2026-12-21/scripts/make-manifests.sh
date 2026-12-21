#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
# Write the fixed source manifests for the portfolio rows from a staged input layout.
set -euo pipefail
root=${1:?usage: make-manifests.sh ROOT}
corpus=${CORPUS:-$root/inputs/corpus}
lua=${LUA_SRC:-$root/inputs/lua/src}
ctest=${CTEST_SRC:-$root/inputs/c-testsuite/tests/single-exec}
rad=${RAD_SRC:-$root/inputs/raddebugger}
out=$root/work/manifests
mkdir -p "$out"

test -f "$corpus/sqlite/sqlite3.c"
test -f "$corpus/sqlite/shell.c"
test -f "$rad/src/raddbg/raddbg_main.c"
test -f "$rad/src/radbin/radbin_main.c"
test -f "$rad/src/raddbg_server/raddbg_server_main.c"
test -f "$rad/src/linker/lnk.c"
test -f "$rad/src/metagen/metagen_main.c"
mkdir -p "$rad/build"

printf '%s\n' "$corpus/sqlite/sqlite3.c" > "$out/sqlite3.list"
printf '%s\n' "$corpus/sqlite/shell.c" > "$out/shell.list"

: > "$out/lua33.list"
while IFS= read -r file; do
    printf '%s\n' "$file" >> "$out/lua33.list"
done < <(find "$lua" -maxdepth 1 -type f -name '*.c' ! -name 'luac.c' | LC_ALL=C sort)
test "$(wc -l < "$out/lua33.list")" -eq 33

: > "$out/musl1336.list"
declare -A seen=()
for pass in 0 1; do
    while IFS= read -r sub; do
        dir=$sub
        if [ "$pass" -eq 0 ]; then
            dir=$sub/x86_64
        fi
        [ -d "$dir" ] || continue
        while IFS= read -r file; do
            base=${file##*/}
            if [ -z "${seen[$base]:-}" ]; then
                seen[$base]=1
                printf '%s\n' "$file" >> "$out/musl1336.list"
            fi
        done < <(find "$dir" -maxdepth 1 -type f -name '*.c' | LC_ALL=C sort)
    done < <(find "$corpus/libc/musl/src" -mindepth 1 -maxdepth 1 -type d | LC_ALL=C sort)
done
test "$(wc -l < "$out/musl1336.list")" -eq 1336

: > "$out/ctest220.list"
while IFS= read -r file; do
    printf '%s\n' "$file" >> "$out/ctest220.list"
done < <(find "$ctest" -maxdepth 1 -type f -name '*.c' | LC_ALL=C sort)
test "$(wc -l < "$out/ctest220.list")" -eq 220

for spec in \
    raddbg:raddbg/raddbg_main.c \
    radbin:radbin/radbin_main.c \
    raddbg_server:raddbg_server/raddbg_server_main.c \
    lnk:linker/lnk.c \
    metagen:metagen/metagen_main.c; do
    name=${spec%%:*}
    relative=${spec#*:}
    printf '%s\n' "$rad/src/$relative" > "$out/$name.list"
    test -f "$out/$name.list"
done

printf 'row\tproject\tunity\ttu_count\tsource_bytes\tsha256\tlist_file\n' > "$root/work/manifest.tsv"
emit_manifest()
{
    local row=$1 project=$2 unity=$3 list=$4 count bytes digest
    count=$(wc -l < "$list")
    bytes=$(while IFS= read -r file; do stat -c '%s' "$file"; done < "$list" | awk '{ s += $1 } END { printf "%d", s }')
    digest=$(while IFS= read -r file; do printf '%s  %s\n' "$(sha256sum "$file" | cut -d ' ' -f 1)" "${file#"$root/"}" ; done < "$list" | sha256sum | cut -d ' ' -f 1)
    printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "$row" "$project" "$unity" "$count" "$bytes" "$digest" "$list" >> "$root/work/manifest.tsv"
}
emit_manifest sqlite3 sqlite 0 "$out/sqlite3.list"
emit_manifest shell sqlite 0 "$out/shell.list"
emit_manifest lua33 lua 0 "$out/lua33.list"
emit_manifest musl1336 musl 0 "$out/musl1336.list"
emit_manifest ctest220 c-testsuite 0 "$out/ctest220.list"
emit_manifest raddbg raddebugger 1 "$out/raddbg.list"
emit_manifest radbin raddebugger 1 "$out/radbin.list"
emit_manifest raddbg_server raddebugger 1 "$out/raddbg_server.list"
emit_manifest lnk raddebugger 1 "$out/lnk.list"
emit_manifest metagen raddebugger 1 "$out/metagen.list"
cat "$root/work/manifest.tsv"
