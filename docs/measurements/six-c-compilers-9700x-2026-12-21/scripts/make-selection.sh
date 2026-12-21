#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
# From the qualification and validation results, select complete cells and separately labeled matched subsets.
#   make-selection.sh ROOT QUALBASE TIMINGBASE
set -euo pipefail
root=${1:?usage: make-selection.sh ROOT QUALBASE TIMINGBASE}
qual=${2:?usage: make-selection.sh ROOT QUALBASE TIMINGBASE}
timing=${3:?usage: make-selection.sh ROOT QUALBASE TIMINGBASE}
status=$qual/qual-status.tsv
validation=$qual/validation/validation.tsv
test -f "$status"
test -f "$validation"
mkdir -p "$timing" "$root/work/matched"
sel=$timing/selection.tsv
printf 'group\trow\tcompiler\tmode\tlist_file\n' > "$sel"
compilers=(gcc clang clang-control tcc buster cuik lance)

validation_status()
{
    local row=$1 compiler=$2 mode=$3 vrow=$row vkind=$mode
    case $row in
        raddbg|radbin|lnk|raddbg_server|metagen) vrow=rad; vkind=unity ;;
    esac
    if [ "$mode" = batch ]; then
        vkind=fresh
    fi
    awk -F '\t' -v r="$vrow" -v c="$compiler" -v k="$vkind" \
        'NR > 1 && $1 == r && $2 == c && $3 == k { print $7; exit }' "$validation"
}

while IFS=$'\t' read -r group row compiler mode tu_total tu_run tu_ok cell_status ok_list; do
    [ -n "${row:-}" ] || continue
    if [ "$row" = row ]; then
        continue
    fi
    if [ "$cell_status" = complete ]; then
        vstatus=$(validation_status "$row" "$compiler" "$mode")
        if [ "$mode" = batch ] && { [ -z "$vstatus" ] || [ "$vstatus" = skipped ]; }; then
            vstatus=$(validation_status "$row" "$compiler" fresh)
        fi
        if [ "$vstatus" = pass ]; then
            list=$root/work/manifests/$row.list
            printf '%s\t%s\t%s\t%s\t%s\n' "$group" "$row" "$compiler" "$mode" "$list" >> "$sel"
        fi
    fi
done < "$status"

intersect_lists()
{
    local out=$1
    shift
    local first=1 list tmp
    for list in "$@"; do
        if [ ! -s "$list" ]; then
            : > "$out"
            return 0
        fi
        if [ "$first" -eq 1 ]; then
            sort -u "$list" > "$out"
            first=0
        else
            tmp=$out.tmp
            comm -12 "$out" <(sort -u "$list") > "$tmp"
            mv "$tmp" "$out"
        fi
    done
}
add_matched()
{
    local group=$1 row=$2 list=$3
    if [ -s "$list" ]; then
        printf 'matched %s %s TUs\n' "$group" "$(wc -l < "$list")" >&2
        for compiler in "${compilers[@]}"; do
            printf '%s\t%s\t%s\tfresh\t%s\n' "$group" "$row" "$compiler" "$list" >> "$sel"
        done
    else
        printf 'no matched subset for %s\n' "$group" >&2
    fi
}

# c-testsuite matched subset: TUs whose objects were compile- and runtime-validated by every non-control compiler.
ct_list=$root/work/matched/ctest220.list
intersect_lists "$ct_list" \
    "$qual/validation/validated/ctest220.gcc.fresh.list" \
    "$qual/validation/validated/ctest220.clang.fresh.list" \
    "$qual/validation/validated/ctest220.tcc.fresh.list" \
    "$qual/validation/validated/ctest220.buster.fresh.list" \
    "$qual/validation/validated/ctest220.cuik.fresh.list" \
    "$qual/validation/validated/ctest220.lance.fresh.list"
add_matched matched-ctest220 ctest220 "$ct_list"

# musl matched subset: TUs compiled by every non-control compiler (objects also pass ELF validation below).
musl_list=$root/work/matched/musl1336.list
intersect_lists "$musl_list" \
    "$qual/ok/headline.musl1336.gcc.fresh.list" \
    "$qual/ok/headline.musl1336.clang.fresh.list" \
    "$qual/ok/headline.musl1336.tcc.fresh.list" \
    "$qual/ok/headline.musl1336.buster.fresh.list" \
    "$qual/ok/headline.musl1336.cuik.fresh.list" \
    "$qual/ok/headline.musl1336.lance.fresh.list"
add_matched matched-musl1336 musl1336 "$musl_list"

# Lua matched subset: TUs compiled by every non-control compiler.
lua_list=$root/work/matched/lua33.list
intersect_lists "$lua_list" \
    "$qual/ok/headline.lua33.gcc.fresh.list" \
    "$qual/ok/headline.lua33.clang.fresh.list" \
    "$qual/ok/headline.lua33.tcc.fresh.list" \
    "$qual/ok/headline.lua33.buster.fresh.list" \
    "$qual/ok/headline.lua33.cuik.fresh.list" \
    "$qual/ok/headline.lua33.lance.fresh.list"
add_matched matched-lua33 lua33 "$lua_list"

rm -rf "$timing/cmds" "$timing/out" "$timing/flags"
bash "$(dirname "$0")/make-commands.sh" "$root" "$timing" "$sel" > "$timing/make.log" 2>&1
wc -l "$timing/plan.tsv"
