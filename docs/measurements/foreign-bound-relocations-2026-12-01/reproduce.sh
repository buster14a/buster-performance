#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Invoke each command under the benchmark host's lock. Arguments are listed in README.md.
set -euo pipefail

mode=$1
inputs=$(realpath -m "$2")
if [[ $mode == inputs ]]; then
    sqlite=$(realpath "$3")
    mkdir -p "$inputs"
    cd "$inputs"
    flags=(-O2 -fPIC -ffunction-sections -fdata-sections -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
    clang "${flags[@]}" -c "$sqlite/sqlite3.c" -o sqlite-plain.o
    clang "${flags[@]}" -fpatchable-function-entry=2 -c "$sqlite/sqlite3.c" -o sqlite-sites.o

    cat >query.c <<'C'
#include "sqlite3.h"
extern int patchable_sites_valid(void);
int main(void)
{
    sqlite3 *db = 0;
    sqlite3_stmt *stmt = 0;
    if (sqlite3_open(":memory:", &db) != SQLITE_OK) return 1;
    if (sqlite3_prepare_v2(db, "with recursive x(n) as (values(1) union all select n+1 from x where n<100) select sum(n) from x", -1, &stmt, 0) != SQLITE_OK) return 2;
    if (sqlite3_step(stmt) != SQLITE_ROW || sqlite3_column_int(stmt, 0) != 5050) return 3;
    if (sqlite3_finalize(stmt) != SQLITE_OK || sqlite3_close(db) != SQLITE_OK) return 4;
#ifdef SITES
    if (patchable_sites_valid() < 1) return 5;
#endif
    return 0;
}
C
    cp query.c query-sites.c
    clang -O2 -fPIC -I"$sqlite" -c query.c -o query-plain.o
    clang -O2 -fPIC -I"$sqlite" -DSITES -c query-sites.c -o query-sites.o

    cat >sites.c <<'C'
#include <stdint.h>
#include <stddef.h>
extern const uintptr_t __start___patchable_function_entries[], __stop___patchable_function_entries[];
int patchable_sites_valid(void)
{
    const uintptr_t *first = __start___patchable_function_entries;
    const uintptr_t *last = __stop___patchable_function_entries;
    if (last == first) return 0;
    for (const uintptr_t *p = first; p < last; ++p) {
        const unsigned char *site = (const unsigned char *)*p;
        if (!site || site[0] != 0x66 || site[1] != 0x90) return 0;
    }
    return 1;
}
C
    clang -O2 -fPIC -c sites.c -o sites.o
    for n in 2048 8192 16384; do
        awk -v n="$n" 'BEGIN { for (i=0;i<n;++i) printf "int leaf_%d(int x) { return x + %d; }\n", i, i }' >"leaves-$n.c"
        clang -O2 -fPIC -ffunction-sections -fpatchable-function-entry=2 -c "leaves-$n.c" -o "leaves-$n.o"
        cat >"check-$n.c" <<C
#include <stdint.h>
extern const uintptr_t __start___patchable_function_entries[], __stop___patchable_function_entries[];
int main(void)
{
    const uintptr_t *table = __start___patchable_function_entries;
    if (__stop___patchable_function_entries - table != $n) return 1;
    for (int i = 0; i < $n; ++i) {
        int (*leaf)(int) = (int (*)(int))table[i];
        if (!leaf || leaf(11) != i + 11) return 2;
    }
    return 0;
}
C
        clang -O2 -fPIC -c "check-$n.c" -o "check-$n.o"
    done
    exit 0
fi

before=$(realpath "$3")
after=$(realpath "$4")
case $5 in
    plain) objects=(query-plain.o sqlite-plain.o) ;;
    sites) objects=(query-sites.o sqlite-sites.o sites.o) ;;
    2048|8192|16384) objects=("check-$5.o" "leaves-$5.o") ;;
    *) exit 2 ;;
esac
cd "$inputs"
output=$(mktemp -d /tmp/buster-registry-XXXXXXXX)
trap 'rm -rf -- "$output"' EXIT
args=(-pie --dynamic-linker /lib64/ld-linux-x86-64.so.2 -o "$output/out"
      "$(gcc -print-file-name=Scrt1.o)" "$(gcc -print-file-name=crti.o)" "$(gcc -print-file-name=crtbeginS.o)"
      "${objects[@]}" "$(gcc -print-file-name=libm.so.6)" "$(gcc -print-file-name=libc.so.6)"
      "$(gcc -print-file-name=crtendS.o)" "$(gcc -print-file-name=crtn.o)")
case $mode in
    check)
        "$before" link-foreign "${args[@]}"
        timeout 10 "$output/out"
        cp "$output/out" "$output/baseline"
        for lanes in default 1 2 8; do
            threads=()
            if [[ $lanes != default ]]; then threads=("--lanes=$lanes"); fi
            "$after" link-foreign "${threads[@]}" "${args[@]}"
            cmp "$output/out" "$output/baseline"
            timeout 10 "$output/out"
        done
        ld.lld "${args[@]}"
        timeout 10 "$output/out"
        ;;
    time)
        pin=()
        threads=()
        case $6 in
            default) ;;
            single) pin=(taskset -c 2); threads=(--lanes=1) ;;
            *) exit 2 ;;
        esac
        "${pin[@]}" "$after" time-runs --runs 21 --warmups 3 --build before "$before" --build after "$after" \
            --list link-foreign "${threads[@]}" "${args[@]}"
        ;;
    *) exit 2 ;;
esac
