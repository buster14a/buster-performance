#!/usr/bin/env bash
set -euo pipefail
DIR="$HOME/buster-fast-bench/5230-5250-agy"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
WB="$DIR/bin/wf_bench"
RES="$DIR/results"
RAD_ROOT="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad"
RAD_BUILD="$RAD_ROOT/raddebugger/build"
CTEST="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/ctest/tests/single-exec"
B="$DIR/base/buster-wf-cc-p0"
T="$DIR/toggle/buster-wf-cc-p0"

TMP="/dev/shm/wf_5230_rt2"
rm -rf "$TMP"
mkdir -p "$TMP/rad_run" "$TMP/win_run" "$TMP/ct_base" "$TMP/ct_stack"
trap 'rm -rf "$TMP"' EXIT

OUT="$RES/partA_runtime_rad_ctest.txt"
{
  echo "=== PRE-RUN LOAD ==="
  cat /proc/loadavg
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
  echo ""
} > "$OUT"

# 1. Build blake3 asm + radbin, radlink, and reference raddbg (to feed to radbin --rdi)
for b3 in sse2 sse41 avx2 avx512; do
  "$CLANG" -c "$RAD_ROOT/raddebugger/src/third_party/blake3/blake3_${b3}_x86-64_unix.S" -o "$TMP/b3_${b3}.o"
done

RAD_FLAGS=(-c -w -O0 -g -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES \
  -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 \
  -DBUILD_GIT_HASH=\"5b0d5f6\" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 \
  -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 \
  -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)

(cd "$RAD_BUILD" && "$B" "${RAD_FLAGS[@]}" ../src/radbin/radbin_main.c -o "$TMP/radbin_base.o")
(cd "$RAD_BUILD" && "$T" --wf-stack-locals "${RAD_FLAGS[@]}" ../src/radbin/radbin_main.c -o "$TMP/radbin_stack.o")
(cd "$RAD_BUILD" && "$CLANG" "${RAD_FLAGS[@]}" ../src/radbin/radbin_main.c -o "$TMP/radbin_c0.o")

(cd "$RAD_BUILD" && "$B" "${RAD_FLAGS[@]}" ../src/linker/lnk.c -o "$TMP/lnk_base.o")
(cd "$RAD_BUILD" && "$T" --wf-stack-locals "${RAD_FLAGS[@]}" ../src/linker/lnk.c -o "$TMP/lnk_stack.o")
(cd "$RAD_BUILD" && "$CLANG" "${RAD_FLAGS[@]}" ../src/linker/lnk.c -o "$TMP/lnk_c0.o")

(cd "$RAD_BUILD" && "$CLANG" "${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o "$TMP/raddbg_c0.o")
"$CLANG" -no-pie -Wl,--start-group "$TMP/raddbg_c0.o" "$TMP"/b3_*.o -latomic -Wl,--end-group \
  -lpthread -lm -lrt -ldl -lX11 -lXext -lXfixes -lXrandr -lGL -lEGL -lfreetype -o "$TMP/raddbg_ref"

for v in base stack c0; do
  "$CLANG" -no-pie -Wl,--start-group "$TMP/radbin_${v}.o" "$TMP"/b3_*.o -latomic -Wl,--end-group -lpthread -lm -lrt -ldl -o "$TMP/radbin_${v}"
  "$CLANG" -no-pie -Wl,--start-group "$TMP/lnk_${v}.o" "$TMP"/b3_*.o -latomic -Wl,--end-group -lpthread -lm -lrt -ldl -o "$TMP/radlink_${v}"
done

# Verify radbin --rdi raddbg_ref outputs are byte-equal
for v in base stack c0; do
  HOME="$TMP/rad_run" "$TMP/radbin_${v}" --rdi "$TMP/raddbg_ref" "--out:$TMP/rad_run/out_${v}.rdi" --thread_count:1 >/dev/null 2>&1
done
cmp -s "$TMP/rad_run/out_base.rdi" "$TMP/rad_run/out_stack.rdi" && cmp -s "$TMP/rad_run/out_base.rdi" "$TMP/rad_run/out_c0.rdi"
echo "radbin --rdi raddbg_ref: byte-equal PASS ($(stat -c %s "$TMP/rad_run/out_base.rdi") B)" >> "$OUT"

# Prepare 7 Windows COFF objects for radlink /BREPRO
for u in 0 1 2 3 4; do
  printf 'struct S%d { int a; int b; };\nint chain%d(int x) { struct S%d s = { x + %d, x ^ %d }; return s.a * 3 + s.b; }\n' \
    "$u" "$u" "$u" $((u+1)) $((u*17+5)) > "$TMP/win_run/u${u}.c"
done
printf 'int chain0(int); int chain1(int); int chain2(int); int chain3(int); int chain4(int);\nint mainCRTStartup(void) { int t = 1; t += chain0(t); t += chain1(t); t += chain2(t); t += chain3(t); t += chain4(t); return t & 0xff; }\n' > "$TMP/win_run/u5.c"
printf 'int _fltused = 0;\n' > "$TMP/win_run/u6.c"
for u in 0 1 2 3 4 5 6; do
  "$CLANG" --target=x86_64-pc-windows-msvc -c -O0 -g -gcodeview -fno-builtin -fno-stack-protector -w "$TMP/win_run/u${u}.c" -o "$TMP/win_run/u${u}.obj"
done
for v in base stack c0; do
  (cd "$TMP/win_run" && rm -f win.exe win.rdi win.pdb && HOME="$TMP/rad_run" "$TMP/radlink_${v}" /BREPRO /NODEFAULTLIB /ENTRY:mainCRTStartup /SUBSYSTEM:CONSOLE /DEBUG:FULL /RAD_DEBUG /RAD_WORKERS:1 /OUT:win.exe u0.obj u1.obj u2.obj u3.obj u4.obj u5.obj u6.obj >/dev/null 2>&1 && cp win.exe "$TMP/win_${v}.exe" && cp win.rdi "$TMP/win_${v}.rdi")
done
cmp -s "$TMP/win_base.exe" "$TMP/win_stack.exe" && cmp -s "$TMP/win_base.rdi" "$TMP/win_stack.rdi"
echo "radlink /BREPRO 7 COFF objs: byte-equal PASS" >> "$OUT"

echo "" >> "$OUT"
echo "=== RAD radbin --rdi raddbg_ref (reps=7) ===" >> "$OUT"
"$WB" --cpu 2 --reps 7 --raw "$RES/raw_rt_radbin.raw" --pair -- \
  "radbin_base"  "$TMP/radbin_base"  --rdi "$TMP/raddbg_ref" "--out:$TMP/rad_run/bench.rdi" --thread_count:1 ::: \
  "radbin_stack" "$TMP/radbin_stack" --rdi "$TMP/raddbg_ref" "--out:$TMP/rad_run/bench.rdi" --thread_count:1 ::: \
  "radbin_c0"    "$TMP/radbin_c0"    --rdi "$TMP/raddbg_ref" "--out:$TMP/rad_run/bench.rdi" --thread_count:1 >> "$OUT" 2>&1

echo "" >> "$OUT"
echo "=== RAD radlink /BREPRO 7 COFF objs (reps=11) ===" >> "$OUT"
"$WB" --cpu 2 --reps 11 -C "$TMP/win_run" --raw "$RES/raw_rt_radlink.raw" --pair -- \
  "radlink_base"  "$TMP/radlink_base"  /BREPRO /NODEFAULTLIB /ENTRY:mainCRTStartup /SUBSYSTEM:CONSOLE /DEBUG:FULL /RAD_DEBUG /RAD_WORKERS:1 /OUT:win.exe u0.obj u1.obj u2.obj u3.obj u4.obj u5.obj u6.obj ::: \
  "radlink_stack" "$TMP/radlink_stack" /BREPRO /NODEFAULTLIB /ENTRY:mainCRTStartup /SUBSYSTEM:CONSOLE /DEBUG:FULL /RAD_DEBUG /RAD_WORKERS:1 /OUT:win.exe u0.obj u1.obj u2.obj u3.obj u4.obj u5.obj u6.obj ::: \
  "radlink_c0"    "$TMP/radlink_c0"    /BREPRO /NODEFAULTLIB /ENTRY:mainCRTStartup /SUBSYSTEM:CONSOLE /DEBUG:FULL /RAD_DEBUG /RAD_WORKERS:1 /OUT:win.exe u0.obj u1.obj u2.obj u3.obj u4.obj u5.obj u6.obj >> "$OUT" 2>&1

# 2. c-testsuite 220u compile + link + run loop (short test binaries)
mapfile -t CT_FILES < <(ls "$CTEST"/[0-9]*.c | sort)
echo "" >> "$OUT"
echo "=== c-testsuite 220u BATCH COMPILE (reps=11) ===" >> "$OUT"
"$WB" --cpu 2 --reps 11 -C "$TMP/ct_base" --raw "$RES/raw_ct_compile.raw" --pair -- \
  "ctest_compile_base"  "$B" -w -c "${CT_FILES[@]}" ::: \
  "ctest_compile_stack" "$T" --wf-stack-locals -w -c "${CT_FILES[@]}" >> "$OUT" 2>&1

# Build all 220 binaries for base and stack, then time running all 220 binaries sequentially!
(cd "$TMP/ct_base"  && "$B" -w -c "${CT_FILES[@]}")
(cd "$TMP/ct_stack" && "$T" --wf-stack-locals -w -c "${CT_FILES[@]}")
for f in "${CT_FILES[@]}"; do
  bn=$(basename "$f" .c)
  "$CLANG" -no-pie "$TMP/ct_base/${bn}.o" -lm -o "$TMP/ct_base/${bn}.exe"
  "$CLANG" -no-pie "$TMP/ct_stack/${bn}.o" -lm -o "$TMP/ct_stack/${bn}.exe"
done
cat <<'SH' > "$TMP/run_220.sh"
#!/usr/bin/env bash
set -euo pipefail
d="$1"
for e in "$d"/*.exe; do
  "$e" >/dev/null
done
SH
chmod +x "$TMP/run_220.sh"
echo "" >> "$OUT"
echo "=== c-testsuite 220u RUN ALL 220 BINARIES (reps=5) ===" >> "$OUT"
"$WB" --cpu 2 --reps 5 --raw "$RES/raw_ct_run220.raw" --pair -- \
  "ctest_run220_base"  "$TMP/run_220.sh" "$TMP/ct_base" ::: \
  "ctest_run220_stack" "$TMP/run_220.sh" "$TMP/ct_stack" >> "$OUT" 2>&1

# Also check clean musl .text sum for base vs toggle_on (in clean fresh dirs!)
mkdir -p "$TMP/musl_b" "$TMP/musl_s"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
mapfile -t MUSL_FILES < "$HOME/buster-fast-bench/wf-ceiling-agy/corpora/musl1336.list"
MUSL_F=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
  "-I$CORP/libc/musl/arch/x86_64" "-I$CORP/libc/musl/arch/generic" "-I$CORP/musl-generated/obj/src/internal" \
  "-I$CORP/libc/musl/src/include" "-I$CORP/libc/musl/src/internal" "-I$CORP/musl-generated/obj/include" \
  "-I$CORP/libc/musl/include")
(cd "$TMP/musl_b" && "$B" "${MUSL_F[@]}" -c "${MUSL_FILES[@]}")
(cd "$TMP/musl_s" && "$T" --wf-stack-locals "${MUSL_F[@]}" -c "${MUSL_FILES[@]}")
echo "" >> "$OUT"
echo "=== MUSL CLEAN .text CHECK ===" >> "$OUT"
python3 - <<PY >> "$OUT"
import glob, subprocess, os
for lbl, d in [("musl_base_cc", "$TMP/musl_b"), ("musl_stack_cc", "$TMP/musl_s")]:
    files = sorted(glob.glob(f"{d}/*.o"))
    tot = 0; fsz = 0
    for f in files:
        fsz += os.path.getsize(f)
        out = subprocess.check_output(["objdump", "-h", f], text=True)
        for line in out.splitlines():
            ps = line.split()
            if len(ps) > 3 and ps[1] == ".text":
                tot += int(ps[2], 16)
    print(f"{lbl}: n_objs={len(files)} text_bytes={tot} file_bytes={fsz}")
PY

{
  echo ""
  echo "=== POST-RUN LOAD ==="
  cat /proc/loadavg
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
} >> "$OUT"
echo "DONE rt_rad_ctest"
