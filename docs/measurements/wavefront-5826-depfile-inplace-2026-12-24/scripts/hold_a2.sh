#!/usr/bin/env bash
set -euo pipefail
D=$HOME/buster-fast-bench/5826-agy
M=$D/main
H=$D/head
O=$D/out
CC=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658

echo "=== PRE-RUN LOAD/PS ==="
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head

mkdir -p "$O/head-bin" "$O/pads"
cp "$O/buster-wf-cc-head" "$O/head-bin/buster-wf-cc"
cp "$O/buster-wf-opt-head" "$O/head-bin/buster-wf-opt"
cp "$O/buster-wf-head" "$O/head-bin/buster-wf"

echo "=== OPTIONS FIXTURE ==="
"$O/wf_gates" --fixture options "$O/head-bin/buster-wf-cc" "$CC" "$O/head-bin/buster-wf"

echo "=== MUSL 1,336 DEPFILES & OBJECTS BYTE-IDENTITY ==="
mapfile -t MUSL < "$O/musl.list"
MF=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
    -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic \
    -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include \
    -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include \
    -I$C/libc/musl/include)

W=/dev/shm/5826-verify
rm -rf "$W"
mkdir -p "$W/main_md" "$W/head_new" "$W/head_ovw" "$W/head_trunc" "$W/strace_main" "$W/strace_head"
(cd "$W/main_md" && "$O/buster-wf-cc-main" -MD "${MF[@]}" -c "${MUSL[@]}")
(cd "$W/head_new" && "$O/buster-wf-cc-head" -MD "${MF[@]}" -c "${MUSL[@]}")
diff -rq "$W/main_md" "$W/head_new"
echo "musl clean build (1336 .o + 1336 .d): BYTE-IDENTICAL"

cp -a "$W/head_new/." "$W/head_ovw/"
(cd "$W/head_ovw" && "$O/buster-wf-cc-head" -MD "${MF[@]}" -c "${MUSL[@]}")
diff -rq "$W/main_md" "$W/head_ovw"
echo "musl same-size overwrite: BYTE-IDENTICAL"

cp -a "$W/head_new/." "$W/head_trunc/"
python3 - "$W/head_trunc" <<'PY'
import glob, os, sys
pad = b'Z' * 8192
for p in glob.glob(os.path.join(sys.argv[1], '*.d')):
    with open(p, 'ab') as f:
        f.write(pad)
PY
(cd "$W/head_trunc" && "$O/buster-wf-cc-head" -MD "${MF[@]}" -c "${MUSL[@]}")
diff -rq "$W/main_md" "$W/head_trunc"
echo "musl longer-to-shorter overwrite (ftruncate): BYTE-IDENTICAL"

# Also check sqlite3.c and hello.c depfiles byte-identical
mkdir -p "$W/single"
printf '#include <stdio.h>\nint main(void) { puts("hello"); return 0; }\n' > "$W/single/hello.c"
"$O/buster-wf-cc-main" -c -MD -w -I$C/sqlite "$C/sqlite/sqlite3.c" -o "$W/single/sq_main.o" -MF "$W/single/sq_main.d"
"$O/buster-wf-cc-head" -c -MD -w -I$C/sqlite "$C/sqlite/sqlite3.c" -o "$W/single/sq_head.o" -MF "$W/single/sq_head.d"
cmp "$W/single/sq_main.o" "$W/single/sq_head.o"
diff -u <(sed 's/sq_main\.o/sq.o/g' "$W/single/sq_main.d") <(sed 's/sq_head\.o/sq.o/g' "$W/single/sq_head.d")
echo "sqlite3.c object + depfile: BYTE-IDENTICAL"

"$O/buster-wf-cc-main" -c -MD "$W/single/hello.c" -o "$W/single/h_main.o" -MF "$W/single/h_main.d"
"$O/buster-wf-cc-head" -c -MD "$W/single/hello.c" -o "$W/single/h_head.o" -MF "$W/single/h_head.d"
cmp "$W/single/h_main.o" "$W/single/h_head.o"
diff -u <(sed 's/h_main\.o/h.o/g' "$W/single/h_main.d") <(sed 's/h_head\.o/h.o/g' "$W/single/h_head.d")
echo "hello.c object + depfile: BYTE-IDENTICAL"

echo "=== STRACE -C: MAIN VS HEAD (MUSL -MD) ==="
echo "-- main new --"
(cd "$W/strace_main" && strace -c "$O/buster-wf-cc-main" -MD "${MF[@]}" -c "${MUSL[@]}") 2>&1 | tee "$O/strace_main_new.txt"
echo "-- main ovw --"
(cd "$W/strace_main" && strace -c "$O/buster-wf-cc-main" -MD "${MF[@]}" -c "${MUSL[@]}") 2>&1 | tee "$O/strace_main_ovw.txt"
echo "-- head new --"
(cd "$W/strace_head" && strace -c "$O/buster-wf-cc-head" -MD "${MF[@]}" -c "${MUSL[@]}") 2>&1 | tee "$O/strace_head_new.txt"
echo "-- head ovw --"
(cd "$W/strace_head" && strace -c "$O/buster-wf-cc-head" -MD "${MF[@]}" -c "${MUSL[@]}") 2>&1 | tee "$O/strace_head_ovw.txt"

rm -rf "$W"

echo "=== BUILDING 8 STANDARD PADS (MAIN + HEAD) ==="
cd "$M"
mapfile -d '' -t zen5 < <(BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags)
read -r -a compile < <(sed -n 's/^buster-wf-cc compile //p' tools/wavefront/drivers.flags)
read -r -a link < <(sed -n 's/^buster-wf-cc link //p' tools/wavefront/drivers.flags)
PADS=(0 528 1056 1584 2112 2640 3168 3696)
for arm in main head; do
    src_dir="$D/$arm"
    for n in "${PADS[@]}"; do
        (
            "$CC" "${zen5[@]}" "${compile[@]}" -DBUSTER_WF_HOT_PAD_BYTES=$n -I"$src_dir/src" -c "$src_dir/tools/wavefront/wf_cc.c" -o "$O/pads/${arm}-p${n}.o"
            "$CC" -DWF_PAD_BYTES=$n -c "$src_dir/tools/wavefront/wf_pad.c" -o "$O/pads/${arm}-pad${n}.o"
            "$CC" "$O/pads/${arm}-pad${n}.o" "$O/pads/${arm}-p${n}.o" -o "$O/pads/${arm}-cc-p${n}" "${link[@]}"
        ) &
        if (( $(jobs -r -p | wc -l) >= 8 )); then wait -n; fi
    done
done
wait
echo "=== CHECK PLACEMENTS ==="
"$O/wf_bench" --check-placements $(printf "$O/pads/main-cc-p%s " "${PADS[@]}") ::: $(printf "$O/pads/head-cc-p%s " "${PADS[@]}")

echo "=== POST-RUN LOAD/PS ==="
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head
