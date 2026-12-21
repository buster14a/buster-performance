#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
# Generate cellbench command files and a plan for the six-compiler portfolio.
#   make-commands.sh ROOT OUTBASE [SELECTION]
# SELECTION, when given, is a TSV of group,row,compiler,mode,list_file. Without it, every full-manifest cell is
# generated. Paths can be overridden by environment for a local dry run.
set -euo pipefail
root=${1:?usage: make-commands.sh ROOT OUTBASE [SELECTION]}
outbase=${2:?usage: make-commands.sh ROOT OUTBASE [SELECTION]}
selection=${3:-}
corpus=${CORPUS:-$root/inputs/corpus}
rad=${RAD_SRC:-$root/inputs/raddebugger}
manifests=$root/work/manifests
test -f "$root/work/manifest.tsv"
test -f "$manifests/sqlite3.list"
mkdir -p "$outbase/cmds" "$outbase/out" "$outbase/flags"
plan=$outbase/plan.tsv
printf 'group\trow\tcompiler\tmode\ttu_total\ttu_run\tsource_bytes_total\tsource_bytes_run\tworkdir\tcommands_file\toutputs_file\n' > "$plan"

gcc_inc=$(gcc -print-file-name=include)
clang_res=$(clang -print-resource-dir)
read -r -a freetype_flags <<< "$(pkg-config --cflags freetype2)"

compiler_path()
{
    local compiler=$1
    case $compiler in
        gcc) printf '%s\n' /usr/bin/gcc ;;
        clang|clang-control) printf '%s\n' /usr/bin/clang ;;
        tcc) printf '%s\n' "${TCC:-$root/tcc/bin/tcc}" ;;
        buster) printf '%s\n' "${BUSTER_CC:-$root/buster/build/buster-wf-cc}" ;;
        cuik) printf '%s\n' "${CUIK:-$root/bin/cuik}" ;;
        lance) printf '%s\n' "${LANCE:-$root/bin/lance}" ;;
        *) printf 'unknown compiler %s\n' "$compiler" >&2; exit 1 ;;
    esac
}

emit_command()
{
    local first=1 arg
    for arg in "$@"; do
        if [ "$first" -eq 1 ]; then
            printf '%s' "$arg"
            first=0
        else
            printf '\t%s' "$arg"
        fi
    done
    printf '\n'
}

fill_flags()
{
    local row=$1 compiler=$2
    FLAGS=()
    local -a base=() defines=() includes=()
    local -a rad_common=(-c -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup
        -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"'
        -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103)
    case $row in
        sqlite3|shell)
            defines=(-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0)
            if [ "$row" = shell ]; then
                defines+=(-DSQLITE_ENABLE_MATH_FUNCTIONS)
            fi
            includes=("-I$corpus/sqlite")
            case $compiler in
                gcc|clang|clang-control) base=(-O0 -w -c) ;;
                tcc|buster) base=(-w -c) ;;
                cuik) base=(-c) ;;
                lance) base=(-O0 -c) ;;
            esac
            FLAGS=("${base[@]}" "${defines[@]}" "${includes[@]}")
            ;;
        lua33)
            defines=(-DLUA_COMPAT_5_3 -DLUA_USE_LINUX)
            case $compiler in
                gcc|clang|clang-control) base=(-O0 -w -std=gnu99 -c) ;;
                tcc|buster) base=(-w -std=gnu99 -c) ;;
                cuik) base=(-c) ;;
                lance) base=(-O0 -std=gnu99 -c) ;;
            esac
            FLAGS=("${base[@]}" "${defines[@]}")
            ;;
        musl1336)
            includes=("-I$corpus/libc/musl/arch/x86_64" "-I$corpus/libc/musl/arch/generic"
                "-I$corpus/musl-generated/obj/src/internal" "-I$corpus/libc/musl/src/include"
                "-I$corpus/libc/musl/src/internal" "-I$corpus/musl-generated/obj/include"
                "-I$corpus/libc/musl/include")
            case $compiler in
                gcc|clang|clang-control)
                    base=(-O0 -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -c) ;;
                tcc|buster)
                    base=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -c) ;;
                cuik) base=(-D_XOPEN_SOURCE=700 -c) ;;
                lance) base=(-O0 -std=c99 -D_XOPEN_SOURCE=700 -c) ;;
            esac
            FLAGS=("${base[@]}" "${includes[@]}")
            ;;
        ctest220)
            case $compiler in
                gcc|clang|clang-control) base=(-O0 -w -c) ;;
                tcc|buster) base=(-w -c) ;;
                cuik) base=(-c) ;;
                lance) base=(-O0 -c) ;;
            esac
            FLAGS=("${base[@]}")
            ;;
        raddbg|radbin|lnk|raddbg_server|metagen)
            case $compiler in
                gcc)
                    FLAGS=(-O0 -w -mcx16 "${rad_common[@]}" -nostdinc -I../src -I../local
                        "${freetype_flags[@]}" -isystem "$gcc_inc"
                        -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include) ;;
                clang|clang-control)
                    FLAGS=(-O0 -w -mcx16 "${rad_common[@]}" -nostdinc -I../src -I../local
                        "${freetype_flags[@]}" -isystem "$clang_res/include"
                        -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include) ;;
                buster)
                    FLAGS=(-O0 -w -mcx16 "${rad_common[@]}" -nostdinc -I../src -I../local
                        "${freetype_flags[@]}" -isystem "$clang_res/include"
                        -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include) ;;
                tcc)
                    FLAGS=(-O0 -w -mcx16 "${rad_common[@]}" -nostdinc -I../src -I../local
                        "${freetype_flags[@]}" "-I${TCC_INCLUDE:-$root/tcc/lib/tcc/include}"
                        -I/usr/include/x86_64-linux-gnu -I/usr/include) ;;
                cuik)
                    FLAGS=("${rad_common[@]}" -I../src -I../local "${freetype_flags[@]}"
                        -I/usr/include/x86_64-linux-gnu -I/usr/include) ;;
                lance)
                    FLAGS=(-O0 "${rad_common[@]}" -I../src -I../local "${freetype_flags[@]}"
                        -I/usr/include/x86_64-linux-gnu -I/usr/include) ;;
            esac
            ;;
        *) printf 'unknown row %s\n' "$row" >&2; exit 1 ;;
    esac
    local saved="$outbase/flags/$row.$compiler.flags"
    : > "$saved"
    for arg in "${FLAGS[@]}"; do
        printf '%s\n' "$arg" >> "$saved"
    done
}

manifest_field()
{
    local row=$1 field=$2
    awk -F '\t' -v row="$row" -v field="$field" 'NR > 1 && $1 == row { print $field; exit }' "$root/work/manifest.tsv"
}

list_bytes()
{
    local list=$1
    while IFS= read -r file; do stat -c '%s' "$file"; done < "$list" | awk '{ s += $1 } END { printf "%d", s }'
}

emit_cell()
{
    local group=$1 row=$2 compiler=$3 mode=$4 list=$5
    local outdir="$outbase/out/$row/$compiler/$mode"
    case $group in
        matched-*) outdir="$outbase/out/$group/$row/$compiler/$mode" ;;
    esac
    mkdir -p "$outdir"
    local cmds="$outbase/cmds/$group.$row.$compiler.$mode.cmds"
    local outputs="$outbase/cmds/$group.$row.$compiler.$mode.outputs"
    : > "$cmds"
    : > "$outputs"
    local bin flags_file
    bin=$(compiler_path "$compiler")
    fill_flags "$row" "$compiler"
    flags_file="$outbase/flags/$row.$compiler.flags"
    mapfile -t srcs < "$list"
    local workdir=$outdir
    case $row in
        raddbg|radbin|lnk|raddbg_server|metagen) workdir=$rad/build ;;
    esac
    if [ "$mode" = batch ]; then
        emit_command "$bin" "${FLAGS[@]}" "${srcs[@]}" >> "$cmds"
        for src in "${srcs[@]}"; do
            printf '%s\n' "$outdir/$(basename "${src%.c}").o" >> "$outputs"
        done
    else
        for src in "${srcs[@]}"; do
            local out="$outdir/$(basename "${src%.c}").o"
            emit_command "$bin" "${FLAGS[@]}" "$src" -o "$out" >> "$cmds"
            printf '%s\n' "$out" >> "$outputs"
        done
    fi
    local tu_total tu_run bytes_total bytes_run
    tu_total=$(manifest_field "$row" 4)
    bytes_total=$(manifest_field "$row" 5)
    tu_run=$(wc -l < "$list")
    bytes_run=$(list_bytes "$list")
    printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' \
        "$group" "$row" "$compiler" "$mode" "$tu_total" "$tu_run" "$bytes_total" "$bytes_run" \
        "$workdir" "$cmds" "$outputs" >> "$plan"
}

if [ -n "$selection" ]; then
    while IFS=$'\t' read -r group row compiler mode list; do
        [ -n "${group:-}" ] || continue
        case $group in \#*) continue ;; esac
        if [ "$group" = group ]; then continue; fi
        emit_cell "$group" "$row" "$compiler" "$mode" "$list"
    done < "$selection"
else
    compilers=(gcc clang clang-control tcc buster cuik lance)
    single_rows=(sqlite3 shell raddbg raddbg_server radbin lnk metagen)
    for row in "${single_rows[@]}"; do
        group=headline
        case $row in raddbg|raddbg_server|radbin|lnk|metagen) group=unity ;; esac
        for compiler in "${compilers[@]}"; do
            emit_cell "$group" "$row" "$compiler" single "$manifests/$row.list"
        done
    done
    many_rows=(lua33 musl1336 ctest220)
    for row in "${many_rows[@]}"; do
        for compiler in "${compilers[@]}"; do
            emit_cell headline "$row" "$compiler" fresh "$manifests/$row.list"
        done
        for compiler in gcc clang clang-control tcc buster; do
            emit_cell headline "$row" "$compiler" batch "$manifests/$row.list"
        done
    done
fi
wc -l "$plan"
