#!/usr/bin/env bash
set -euo pipefail
D=$HOME/buster-fast-bench/5826-agy
M=$D/main
O=$D/out
CC=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658

echo "=== PRE-RUN LOAD/PS ==="
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head

cd "$M"
mapfile -d '' -t zen5 < <(BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags)
read -r -a compile < <(sed -n 's/^buster-wf-cc compile //p' tools/wavefront/drivers.flags)
read -r -a link < <(sed -n 's/^buster-wf-cc link //p' tools/wavefront/drivers.flags)

"$CC" "${zen5[@]}" "${compile[@]}" -Isrc -c tools/wavefront/wf_cc.c -o "$O/main_cc.o"
"$CC" "$O/main_cc.o" -o "$O/buster-wf-cc-main" "${link[@]}"
"$CC" -O2 -Wall -Wextra -Werror tools/wavefront/wf_bench.c -o "$O/wf_bench" -lm
"$CC" -O2 -Wall -Wextra -Werror "$D/step0_price.c" -o "$O/step0_price"
"$CC" -O2 -Wall -Wextra -Werror "$D/spawnn.c" -o "$O/spawnn"

python3 - "$C/libc/musl/src" > "$O/musl.list" <<'PY'
import os, sys
root = sys.argv[1]
subdirs = sorted(d for d in os.listdir(root) if not d.startswith('.') and os.path.isdir(os.path.join(root, d)))
seen = set()
out = []
for pass_idx in (0, 1):
    for sd in subdirs:
        d = os.path.join(root, sd, 'x86_64') if pass_idx == 0 else os.path.join(root, sd)
        if not os.path.isdir(d):
            continue
        for f in sorted(os.listdir(d)):
            if f.endswith('.c') and f not in seen:
                seen.add(f)
                out.append(os.path.join(d, f))
for p in out:
    print(p)
PY

mapfile -t MUSL < "$O/musl.list"
MF=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
    -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic \
    -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include \
    -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include \
    -I$C/libc/musl/include)

W=/dev/shm/5826-step0
rm -rf "$W" "$D/btrfs-step0"
mkdir -p "$W/sizes" "$W/price" "$W/ovw" "$W/hello" "$D/btrfs-step0"
(cd "$W/sizes" && "$O/buster-wf-cc-main" -MD "${MF[@]}" -c "${MUSL[@]}")
stat -c '%s' "$W/sizes"/*.d > "$O/musl_dep_sizes.txt"
echo "=== MUSL DEPFILE SIZES ==="
python3 - "$O/musl_dep_sizes.txt" <<'PY'
import sys
xs = sorted(int(l) for l in open(sys.argv[1]))
n = len(xs)
print(f"depfiles={n} total={sum(xs)} min={xs[0]} p25={xs[n//4]} med={xs[n//2]} mean={sum(xs)/n:.1f} p75={xs[3*n//4]} p95={xs[int(n*0.95)]} max={xs[-1]} gt4k={sum(x>4096 for x in xs)}")
PY

echo "=== STEP 0 PRICE: TMPFS ==="
taskset -c 2 "$O/step0_price" tmpfs "$W/price" "$O/musl_dep_sizes.txt" | tee "$O/price_tmpfs.tsv"

echo "=== STEP 0 PRICE: BTRFS ==="
taskset -c 2 "$O/step0_price" btrfs "$D/btrfs-step0" "$O/musl_dep_sizes.txt" | tee "$O/price_btrfs.tsv"

echo "=== BASELINE MAIN WHOLE-CORE (CPU 2, TMPFS) ==="
# Warm up ovw dir
(cd "$W/ovw" && "$O/buster-wf-cc-main" -MD "${MF[@]}" -c "${MUSL[@]}")

echo "-- musl ovw plain (10 runs) --"
(cd "$W/ovw" && perf stat -a -C 2 -x, -e cycles:u,cycles:k,instructions:u,instructions:k -- taskset -c 2 "$O/spawnn" 10 "$O/buster-wf-cc-main" "${MF[@]}" -c "${MUSL[@]}") 2>&1 | tee "$O/base_musl_ovw_plain.csv"

echo "-- musl ovw -MD (10 runs) --"
(cd "$W/ovw" && perf stat -a -C 2 -x, -e cycles:u,cycles:k,instructions:u,instructions:k -- taskset -c 2 "$O/spawnn" 10 "$O/buster-wf-cc-main" -MD "${MF[@]}" -c "${MUSL[@]}") 2>&1 | tee "$O/base_musl_ovw_md.csv"

# New-file musl: 5 runs, clean dir each time outside perf stat
echo "-- musl new -MD (5 runs, median) --"
rm -f "$O/base_musl_new_md.csv"
for i in 1 2 3 4 5; do
    rm -rf "$W/newrun"; mkdir -p "$W/newrun"
    (cd "$W/newrun" && perf stat -a -C 2 -x, -e cycles:u,cycles:k,instructions:u,instructions:k -- taskset -c 2 "$O/buster-wf-cc-main" -MD "${MF[@]}" -c "${MUSL[@]}") 2>> "$O/base_musl_new_md.csv"
done
cat "$O/base_musl_new_md.csv"

# One-header unit (hello.c)
printf '#include <stdio.h>\nint main(void) { puts("hello"); return 0; }\n' > "$W/hello/hello.c"
(cd "$W/hello" && "$O/buster-wf-cc-main" -c -MD hello.c -o hello.o)
echo "-- hello ovw plain (100 runs) --"
(cd "$W/hello" && perf stat -a -C 2 -x, -e cycles:u,cycles:k,instructions:u,instructions:k -- taskset -c 2 "$O/spawnn" 100 "$O/buster-wf-cc-main" -c hello.c -o hello.o) 2>&1 | tee "$O/base_hello_ovw_plain.csv"
echo "-- hello ovw -MD (100 runs) --"
(cd "$W/hello" && perf stat -a -C 2 -x, -e cycles:u,cycles:k,instructions:u,instructions:k -- taskset -c 2 "$O/spawnn" 100 "$O/buster-wf-cc-main" -c -MD hello.c -o hello.o) 2>&1 | tee "$O/base_hello_ovw_md.csv"

rm -rf "$W" "$D/btrfs-step0"

echo "=== POST-RUN LOAD/PS ==="
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head
