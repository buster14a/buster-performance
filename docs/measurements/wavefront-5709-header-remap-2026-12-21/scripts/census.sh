#!/bin/bash
# census.sh CC WF SQLITE_DIR WRAP_C OUT_DIR: which drivers map a header into the source arena's top range and which
# remap that range anonymous again, from strace's mmap and madvise calls. CC is buster-wf-cc, WF buster-wf, both main's.
# The arena is the 2 MiB-aligned address that the MADV_NOHUGEPAGE call after the engine's first anonymous mmap of
# 194 MiB or more names (194 MiB, 196 for a medium unit, 260 in a batch). A file mapped PROT_READ and MAP_FIXED at the arena is the unit's source; one
# mapped anywhere else is a header. An anonymous MAP_FIXED|MAP_NORESERVE mapping at the arena is wf_unmap_source's
# remap of the source; one anywhere else is the header-range remap of wf_prepare_unit_cold.
set -u
cc=${1:?buster-wf-cc}; wf=${2:?buster-wf}; s=${3:?the sqlite directory}; wrap=${4:?wrap.c}; out=${5:?an output directory}
mkdir -p "$out"
opts=(-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
status=0
run()
{
    local name=$1; shift
    (cd "$out" && strace -f -qq -e trace=mmap,madvise -o "$name.strace" "$@" > "$name.log" 2>&1)
    local rc=$?
    ((rc == 0)) || status=1
    awk -v name="$name" -v rc="$rc" '
        function at_of(line) { match(line, /mmap\(0x[0-9a-f]+/); return substr(line, RSTART + 5, RLENGTH - 5) }
        arena == "" && pending == "" && /mmap\(NULL, [0-9]+, PROT_READ\|PROT_WRITE, MAP_PRIVATE\|MAP_ANONYMOUS\|MAP_NORESERVE/ {
            match($0, /mmap\(NULL, [0-9]+/); size = substr($0, RSTART + 11, RLENGTH - 11) + 0
            if (size >= 203423744) { pending = sprintf("%d", size - 2097152) }
        }
        arena == "" && pending != "" && index($0, ", " pending ", MADV_NOHUGEPAGE)") > 0 {
            match($0, /madvise\(0x[0-9a-f]+/); arena = substr($0, RSTART + 8, RLENGTH - 8)
        }
        arena != "" && /PROT_READ, MAP_PRIVATE\|MAP_FIXED, [0-9]+, 0\)/ { if (at_of($0) == arena) { srcmaps += 1 } else { hdrmaps += 1 } }
        arena != "" && /MAP_FIXED\|MAP_ANONYMOUS\|MAP_NORESERVE/ { if (at_of($0) == arena) { srcre += 1 } else { hdrre += 1 } }
        END { printf "%s\texit %d\tarena %s\tsource maps %d\tsource remaps %d\theader maps %d\theader-range remaps %d\n", name, rc, arena, srcmaps, srcre, hdrmaps, hdrre }
    ' "$out/$name.strace"
}
run cc-shell "$cc" -w -c -I"$s" "${opts[@]}" "$s/shell.c" -o shell-single.o
run cc-wrap "$cc" -w -c -I"$s" "${opts[@]}" "$wrap" -o wrap-single.o
run cc-batch2 "$cc" -w -c -I"$s" "${opts[@]}" "$s/shell.c" "$wrap"
run wf-warm-shell "$wf" --bench-warm 3 "$s/shell.c" warm-shell.o -I"$s" "${opts[@]}"
run wf-warm-sqlite "$wf" --bench-warm 3 "$s/sqlite3.c" warm-sqlite.o -I"$s" "${opts[@]}"
exit $status
