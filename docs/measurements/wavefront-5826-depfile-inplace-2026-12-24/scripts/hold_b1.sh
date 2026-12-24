#!/usr/bin/env bash
set -euo pipefail
D=$HOME/buster-fast-bench/5826-agy
O=$D/out
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658

echo "=== PRE-RUN LOAD/PS ==="
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head

mapfile -t MUSL < "$O/musl.list"
MF=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
    -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic \
    -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include \
    -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include \
    -I$C/libc/musl/include)

W=/dev/shm/5826-b1
BTRFS=$D/btrfs-b1
rm -rf "$W" "$BTRFS"
mkdir -p "$W/musl_m" "$W/musl_h" "$W/one_m" "$W/one_h" "$W/hello_m" "$W/hello_h" "$W/src" "$BTRFS/musl_m" "$BTRFS/musl_h"

printf '#ifndef ONE_H\n#define ONE_H\nint one_add(int a, int b);\n#endif\n' > "$W/src/one.h"
printf '#include "one.h"\nint one_add(int a, int b) { return a + b; }\n' > "$W/src/one.c"
printf '#include <stdio.h>\nint main(void) { puts("hello"); return 0; }\n' > "$W/src/hello.c"

# Pre-populate overwrite dirs (separate dirs for main and head per llm-memory rule!)
(cd "$W/musl_m" && "$O/pads/main-cc-p0" -MD "${MF[@]}" -c "${MUSL[@]}")
(cd "$W/musl_h" && "$O/pads/head-cc-p0" -MD "${MF[@]}" -c "${MUSL[@]}")
(cd "$BTRFS/musl_m" && "$O/pads/main-cc-p0" -MD "${MF[@]}" -c "${MUSL[@]}")
(cd "$BTRFS/musl_h" && "$O/pads/head-cc-p0" -MD "${MF[@]}" -c "${MUSL[@]}")
(cd "$W/one_m" && "$O/pads/main-cc-p0" -c -MD -I"$W/src" "$W/src/one.c" -o one.o)
(cd "$W/one_h" && "$O/pads/head-cc-p0" -c -MD -I"$W/src" "$W/src/one.c" -o one.o)
(cd "$W/hello_m" && "$O/pads/main-cc-p0" -c -MD "$W/src/hello.c" -o hello.o)
(cd "$W/hello_h" && "$O/pads/head-cc-p0" -c -MD "$W/src/hello.c" -o hello.o)

OUT=$O/whole_core_b1.tsv
printf "bench\tpad\tarm\tround\tn\tcycles_u\tcycles_k\tinsns_u\tinsns_k\n" > "$OUT"

measure_one() {
    local bench=$1 pad=$2 arm=$3 round=$4 n=$5 cwd=$6
    shift 6
    local tmp="$W/p.csv"
    (cd "$cwd" && perf stat -a -C 2 -x, -e cycles:u,cycles:k,instructions:u,instructions:k -- taskset -c 2 "$O/spawnn" "$n" "$@") 2> "$tmp"
    python3 - "$bench" "$pad" "$arm" "$round" "$n" "$tmp" >> "$OUT" <<'PY'
import sys
bench, pad, arm, rnd, n, path = sys.argv[1:]
vals = {}
for line in open(path):
    parts = line.strip().split(',')
    if len(parts) >= 3:
        vals[parts[2]] = parts[0]
print(f"{bench}\t{pad}\t{arm}\t{rnd}\t{n}\t{vals['cycles:u']}\t{vals['cycles:k']}\t{vals['instructions:u']}\t{vals['instructions:k']}")
PY
}

# Measure at pad 0 and pad 528 (pad 528 has identical 7/7 symbol placement between main and head!)
for pad in 0 528; do
    MAIN_BIN="$O/pads/main-cc-p${pad}"
    HEAD_BIN="$O/pads/head-cc-p${pad}"
    for r in 1 2 3 4 5; do
        measure_one "musl_ovw_md_tmpfs" "$pad" main "$r" 3 "$W/musl_m" "$MAIN_BIN" -MD "${MF[@]}" -c "${MUSL[@]}"
        measure_one "musl_ovw_md_tmpfs" "$pad" head "$r" 3 "$W/musl_h" "$HEAD_BIN" -MD "${MF[@]}" -c "${MUSL[@]}"

        measure_one "musl_ovw_plain_tmpfs" "$pad" main "$r" 3 "$W/musl_m" "$MAIN_BIN" "${MF[@]}" -c "${MUSL[@]}"
        measure_one "musl_ovw_plain_tmpfs" "$pad" head "$r" 3 "$W/musl_h" "$HEAD_BIN" "${MF[@]}" -c "${MUSL[@]}"

        rm -rf "$W/new_m" "$W/new_h"; mkdir -p "$W/new_m" "$W/new_h"
        measure_one "musl_new_md_tmpfs" "$pad" main "$r" 1 "$W/new_m" "$MAIN_BIN" -MD "${MF[@]}" -c "${MUSL[@]}"
        measure_one "musl_new_md_tmpfs" "$pad" head "$r" 1 "$W/new_h" "$HEAD_BIN" -MD "${MF[@]}" -c "${MUSL[@]}"

        measure_one "one_hdr_ovw_md_tmpfs" "$pad" main "$r" 40 "$W/one_m" "$MAIN_BIN" -c -MD -I"$W/src" "$W/src/one.c" -o one.o
        measure_one "one_hdr_ovw_md_tmpfs" "$pad" head "$r" 40 "$W/one_h" "$HEAD_BIN" -c -MD -I"$W/src" "$W/src/one.c" -o one.o

        measure_one "one_hdr_ovw_plain_tmpfs" "$pad" main "$r" 40 "$W/one_m" "$MAIN_BIN" -c -I"$W/src" "$W/src/one.c" -o one.o
        measure_one "one_hdr_ovw_plain_tmpfs" "$pad" head "$r" 40 "$W/one_h" "$HEAD_BIN" -c -I"$W/src" "$W/src/one.c" -o one.o

        measure_one "hello_ovw_md_tmpfs" "$pad" main "$r" 40 "$W/hello_m" "$MAIN_BIN" -c -MD "$W/src/hello.c" -o hello.o
        measure_one "hello_ovw_md_tmpfs" "$pad" head "$r" 40 "$W/hello_h" "$HEAD_BIN" -c -MD "$W/src/hello.c" -o hello.o

        measure_one "hello_ovw_plain_tmpfs" "$pad" main "$r" 40 "$W/hello_m" "$MAIN_BIN" -c "$W/src/hello.c" -o hello.o
        measure_one "hello_ovw_plain_tmpfs" "$pad" head "$r" 40 "$W/hello_h" "$HEAD_BIN" -c "$W/src/hello.c" -o hello.o
    done
done

# Also btrfs overwrite musl -MD at pad 528 (5 rounds)
for r in 1 2 3 4 5; do
    measure_one "musl_ovw_md_btrfs" 528 main "$r" 1 "$BTRFS/musl_m" "$O/pads/main-cc-p528" -MD "${MF[@]}" -c "${MUSL[@]}"
    measure_one "musl_ovw_md_btrfs" 528 head "$r" 1 "$BTRFS/musl_h" "$O/pads/head-cc-p528" -MD "${MF[@]}" -c "${MUSL[@]}"
done

rm -rf "$W" "$BTRFS"

echo "=== SUMMARY (MEDIAN PER-COMPILE WHOLE-CORE CYCLES) ==="
python3 - "$OUT" <<'PY'
import sys, statistics, collections
rows = collections.defaultdict(list)
for i, line in enumerate(open(sys.argv[1])):
    if i == 0: continue
    bench, pad, arm, rnd, n, cu, ck, iu, ik = line.strip().split('\t')
    n = float(n)
    rows[(bench, pad, arm)].append((float(cu)/n, float(ck)/n, (float(cu)+float(ck))/n, float(iu)/n, float(ik)/n))

keys = sorted({(b, p) for (b, p, _) in rows})
print(f"{'bench':<24} {'pad':>4} | {'main_tot_M':>10} {'head_tot_M':>10} {'delta%':>8} | {'main_k_M':>8} {'head_k_M':>8} | {'main_u_M':>8} {'head_u_M':>8}")
for b, p in keys:
    m = rows[(b, p, 'main')]
    h = rows[(b, p, 'head')]
    mt = statistics.median(x[2] for x in m) / 1e6
    ht = statistics.median(x[2] for x in h) / 1e6
    mk = statistics.median(x[1] for x in m) / 1e6
    hk = statistics.median(x[1] for x in h) / 1e6
    mu = statistics.median(x[0] for x in m) / 1e6
    hu = statistics.median(x[0] for x in h) / 1e6
    pct = (ht / mt - 1.0) * 100.0
    print(f"{b:<24} {p:>4} | {mt:10.3f} {ht:10.3f} {pct:+7.2f}% | {mk:8.3f} {hk:8.3f} | {mu:8.3f} {hu:8.3f}")
PY

echo "=== POST-RUN LOAD/PS ==="
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head
