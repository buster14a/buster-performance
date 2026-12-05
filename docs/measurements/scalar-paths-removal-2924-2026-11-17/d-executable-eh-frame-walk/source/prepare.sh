#!/usr/bin/env bash
set -euo pipefail

repo="$1"
here="$(dirname -- "$0")"
dir="$repo/src/buster/compiler"
function show_function() {
    awk -v signature="$1" 'index($0, signature) == 1 { printing = 1 } printing { print } printing && /^}$/ { printing = 0 }'
}
{
    sed -n '/^typedef uint32_t \(SymbolId\|NameId\|AtomId\|FixupId\);/p' "$dir/link.c"
    echo 'typedef struct Arena Arena;'
    echo 'typedef struct String8 String8;'
    echo 'typedef unsigned int LinkError;'
    awk '/^typedef struct LinkNames / { printing = 1 } /^\/\/ How many records of each table/ { exit } printing' "$dir/link.c"
    rg '^#define BUSTER_LINK_FIXUP_(KIND|WIDE|PC32) ' "$dir/link.c"
    rg '^#define BUSTER_EXECUTABLE_EH_(FRAME_CIES|PE_PCREL_SDATA4) ' "$dir/executable.c"
    for wanted in 'static uint32_t executable_load32(' 'static bool executable_leb128(' 'static uint32_t executable_pointer_bytes(' 'static bool executable_cie_indexable('; do
        show_function "$wanted" < "$dir/executable.c"
    done
    show_function 'static int64_t link_fixup_addend(' < "$dir/link.c"
    git -C "$repo" show HEAD:src/buster/compiler/executable_impl.c |
        show_function 'static uint32_t executable_eh_frame_walk(' |
        sed 's/static uint32_t executable_eh_frame_walk(/static __attribute__((noinline)) uint32_t executable_eh_frame_walk_base(/'
    show_function 'static uint32_t executable_eh_frame_walk(' < "$dir/executable_impl.c" |
        sed 's/static uint32_t executable_eh_frame_walk(/static __attribute__((noinline)) uint32_t executable_eh_frame_walk_head(/'
} > "$here/walk.inc"
