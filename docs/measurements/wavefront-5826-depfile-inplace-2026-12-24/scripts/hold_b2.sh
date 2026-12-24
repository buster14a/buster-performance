#!/usr/bin/env bash
set -euo pipefail
D=$HOME/buster-fast-bench/5826-agy
O=$D/out
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
PADS=(0 528 1056 1584 2112 2640 3168 3696)

echo "=== PRE-RUN LOAD/PS ==="
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head

mapfile -t MUSL < "$O/musl.list"
MF=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
    -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic \
    -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include \
    -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include \
    -I$C/libc/musl/include)

W=/dev/shm/5826-b2
rm -rf "$W"
mkdir -p "$W/cp" "$W/sq" "$W/one_m" "$W/one_h" "$W/musl_m" "$W/musl_h" "$W/src" "$O/sweep_raw"

printf '#ifndef ONE_H\n#define ONE_H\nint one_add(int a, int b);\n#endif\n' > "$W/src/one.h"
printf '#include "one.h"\nint one_add(int a, int b) { return a + b; }\n' > "$W/src/one.c"

# Pre-populate overwrite dirs (separate per arm!)
(cd "$W/musl_m" && "$O/pads/main-cc-p0" -MD "${MF[@]}" -c "${MUSL[@]}")
(cd "$W/musl_h" && "$O/pads/head-cc-p0" -MD "${MF[@]}" -c "${MUSL[@]}")
(cd "$W/one_m" && "$O/pads/main-cc-p0" -c -MD -I"$W/src" "$W/src/one.c" -o one.o)
(cd "$W/one_h" && "$O/pads/head-cc-p0" -c -MD -I"$W/src" "$W/src/one.c" -o one.o)

run_pad() {
    local name=$1 pad=$2 reps=$3 copies=$4 bytes=$5
    shift 5
    local log="$O/sweep_raw/${name}_p${pad}.txt"
    "$O/wf_bench" --reps "$reps" --copies "$copies" --copy-dir "$W/cp" --bytes "$bytes" --pair -- "$@" > "$log" 2>&1
    local line
    line=$(grep '^copies | head ' "$log" || true)
    local ctrl
    ctrl=$(grep '^control |' "$log" || true)
    printf "%-14s p%-4s | %s | %s\n" "$name" "$pad" "$line" "$ctrl"
}

echo "=== 8-PAD PAIRED SWEEP (--copies 4 on sqlite3/one_hdr, --copies 2 on musl) ==="
for p in "${PADS[@]}"; do
    M="$O/pads/main-cc-p${p}"
    H="$O/pads/head-cc-p${p}"
    run_pad "sqlite3_plain" "$p" 15 4 9507037 \
        main "$M" -c -w -I"$C/sqlite" "$C/sqlite/sqlite3.c" -o "$W/sq/main.o" ::: \
        head "$H" -c -w -I"$C/sqlite" "$C/sqlite/sqlite3.c" -o "$W/sq/head.o"
done

for p in "${PADS[@]}"; do
    M="$O/pads/main-cc-p${p}"
    H="$O/pads/head-cc-p${p}"
    run_pad "one_hdr_md" "$p" 25 4 0 \
        main "$M" -c -MD -I"$W/src" "$W/src/one.c" -o "$W/one_m/one.o" ::: \
        head "$H" -c -MD -I"$W/src" "$W/src/one.c" -o "$W/one_h/one.o"
done

for p in "${PADS[@]}"; do
    M="$O/pads/main-cc-p${p}"
    H="$O/pads/head-cc-p${p}"
    run_pad "one_hdr_plain" "$p" 25 4 0 \
        main "$M" -c -I"$W/src" "$W/src/one.c" -o "$W/one_m/one.o" ::: \
        head "$H" -c -I"$W/src" "$W/src/one.c" -o "$W/one_h/one.o"
done

# For musl batch, run each arm in its own output dir via small wrapper or cwd (note: wf_bench runs in cwd,
# so plain and -MD write *.o and *.d into cwd; use distinct subdirs via --manifest? No, -MD overwrites same-size
# identically, or even simpler: run musl_md and musl_plain in $W/musl_m since BOTH main and head produce byte-identical
# same-size .o and .d files! Even on tmpfs, byte-identical same-size overwrite has zero btrfs-truncate hazard!)
(cd "$W/musl_m" && for p in "${PADS[@]}"; do
    M="$O/pads/main-cc-p${p}"
    H="$O/pads/head-cc-p${p}"
    run_pad "musl_md" "$p" 9 2 0 \
        main "$M" -MD "${MF[@]}" -c "${MUSL[@]}" ::: \
        head "$H" -MD "${MF[@]}" -c "${MUSL[@]}"
    run_pad "musl_plain" "$p" 9 2 0 \
        main "$M" "${MF[@]}" -c "${MUSL[@]}" ::: \
        head "$H" "${MF[@]}" -c "${MUSL[@]}"
done)

rm -rf "$W"
echo "=== POST-RUN LOAD/PS ==="
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head
