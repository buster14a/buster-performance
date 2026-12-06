#!/usr/bin/env bash
set -euo pipefail

repo="$1"
base="${2:-HEAD}"
here="$(dirname -- "$0")"
dir="$repo/src/buster/compiler"
function show_function() {
    awk -v signature="$1" 'index($0, signature) == 1 && $0 !~ /;$/ { printing = 1 } printing { print } printing && /^}$/ { printing = 0 }'
}
{
    rg '^#define BUSTER_EMISSION_X86_(DWARF_REGISTERS|RSP) ' "$dir/emission_metadata.c"
    sed -n '/^typedef enum EmissionFrameKind$/,/^} EmissionFrameKind;/p' "$dir/emission_metadata.c"
    sed -n '/^typedef struct EmissionFrameRow /,/^};/p' "$dir/emission_metadata.c"
    rg '^#define BUSTER_UNWIND_(EVENTS|ROWS|ROW_STATES) ' "$dir/unwind.c"
    sed -n '/^typedef struct UnwindFunction /,/^};/p; /^typedef struct UnwindWriter /,/^};/p' "$dir/unwind.c"
    for wanted in 'static void unwind_integer(' 'static void unwind_uleb(' 'static uint32_t unwind_advance_size(' 'static void unwind_advance('; do
        show_function "$wanted" < "$dir/unwind.c"
    done
    git -C "$repo" show "$base:src/buster/compiler/unwind.c" | show_function 'static void unwind_sleb('
    git -C "$repo" show "$base:src/buster/compiler/unwind.c" |
        show_function 'static void unwind_rows_scalar(' |
        sed 's/static void unwind_rows_scalar(/static __attribute__((noinline)) void unwind_rows_base(/'
    for wanted in 'static void unwind_row_wide(' 'static inline void unwind_row_leb(' 'static inline __attribute__((always_inline)) void unwind_rows_impl('; do
        show_function "$wanted" < "$dir/unwind.c"
    done
    show_function 'static void unwind_rows(' < "$dir/unwind.c" |
        sed 's/static void unwind_rows(/static __attribute__((noinline)) void unwind_rows_head(/'
} > "$here/rows.inc"
