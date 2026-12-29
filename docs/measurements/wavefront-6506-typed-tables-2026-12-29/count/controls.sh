#!/bin/bash
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd)
cd "$D"
for arm in "$@"; do
    # Each arm starts with the same empty output directory, path lengths and manifest text.
    mkdir "$D/batch"
    cd "$D/batch"
    for n in sqlite3 shell lua33 ctest220 musl1336; do
        flags=(-w -c -isystem "$(clang -print-resource-dir)/include")
        src=()
        case $n in
            sqlite3)
                flags+=(-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$C/sqlite")
                src+=("$C/sqlite/sqlite3.c" -o "$n.o")
                ;;
            shell)
                flags+=("-I$C/sqlite")
                src+=("$C/sqlite/shell.c" -o "$n.o")
                ;;
            lua33)
                flags+=(-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX)
                printf '%s\n' "$I"/lua/src/*.c | grep -v '/luac.c$' >"$n.list"
                ;;
            ctest220) printf '%s\n' "$I"/c-testsuite/tests/single-exec/*.c >"$n.list" ;;
            musl1336)
                flags=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 "-I$M/arch/x86_64" "-I$M/arch/generic"
                       "-I$C/musl-generated/obj/src/internal" "-I$M/src/include" "-I$M/src/internal"
                       "-I$C/musl-generated/obj/include" "-I$M/include" -c)
                printf '%s\n' "$M"/src/*/x86_64/*.c "$M"/src/*/*.c | awk -F / '!seen[$NF]++' >"$n.list"
                sed "s@^$M/@@" "$n.list" | sort | sha256sum | grep -q '^7572aa039a4d9107b5d6336e6fc2443db84406a76e34de9019d50eab98fed22d'
                ;;
        esac
        if test ${#src[@]} = 0; then
            test "$(wc -l <"$n.list")" = "${n//[a-z]/}"
            awk -v dir="$n" 'BEGIN{print "#buster-wf-manifest-v1"}{printf "job j%d\nsrc %s\nobj %s-%d.o\ndep \ntarget \n",NR,$0,dir,NR}' "$n.list" >"$n.manifest"
            src+=("@$n.manifest")
        fi
        BLOCKS_OUT="$D/$arm-$n.bin" "$D/$arm" "${flags[@]}" "${src[@]}" >"$D/$arm-$n.log" 2>&1 || { tail -c 768 "$D/$arm-$n.log"; exit 1; }
        bash "$here/summarize.sh" "$arm" "$n"
    done
    find . -type f -name '*.o' -print0 |sort -z |xargs -0 sha256sum >"$D/$arm.objects"
    test "$(wc -l <"$D/$arm.objects")" -eq 1591
    cmp "$D/parent.objects" "$D/$arm.objects"
    cd "$D"
    mv batch "$(mktemp -d "$D/checked.$arm.XXXXXX")/objects"
done
