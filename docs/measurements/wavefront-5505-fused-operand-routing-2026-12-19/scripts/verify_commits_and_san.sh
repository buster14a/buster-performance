#!/usr/bin/env bash
set -euo pipefail
WORK="$HOME/buster-fast-bench/5505-agy"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
BIN="$WORK/bin"
RAW="$WORK/raw/part2"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
RAD="$WORK/corpora/rad/raddebugger"
HDR="$WORK/corpora/rad/headers"
RADF=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I"$RAD/src" -I"$RAD/local" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -isystem "$HDR/gui" -isystem "$HDR/clang" -isystem "$HDR/system")

# Build tiny instrumented counter copy of src_p2 (zero change to timed bins)
rm -rf "$WORK/src_p2_cnt"
cp -a "$WORK/src_p2" "$WORK/src_p2_cnt"
python3 - <<'PY'
import os
d = os.path.expanduser("~/buster-fast-bench/5505-agy/src_p2_cnt")
hp = f"{d}/src/buster/compiler/c5505_proto.h"
h = open(hp).read()
h = h.replace("static WfC5505State g_wf_c5505 __attribute__((aligned(64)));",
              "static WfC5505State g_wf_c5505 __attribute__((aligned(64)));\nstatic uint64_t g_c5505_refreshes, g_c5505_mem_hits, g_c5505_mem_steps, g_c5505_enter, g_c5505_commit, g_c5505_bail;")
h = h.replace("    st->win_base = base;\n", "    st->win_base = base;\n    g_c5505_refreshes += 1u;\n")
open(hp, "w").write(h)

lp = f"{d}/src/buster/compiler/c_wavefront_lower.c"
l = open(lp).read()
l = l.replace("if (wf_c5505_eval_tree_arm2(eng, p, elen, d_osp, &result))\n                        {\n                            return result;\n                        }",
              "g_c5505_enter += 1u;\n                        if (wf_c5505_eval_tree_arm2(eng, p, elen, d_osp, &result))\n                        {\n                            g_c5505_commit += 1u;\n                            return result;\n                        }\n                        g_c5505_bail += 1u;")
l = l.replace("if (wf_c5505_eval_flat_arm3(eng, p, elen, opm, d_osp, &result))\n                        {\n                            return result;\n                        }",
              "g_c5505_enter += 1u;\n                        if (wf_c5505_eval_flat_arm3(eng, p, elen, opm, d_osp, &result))\n                        {\n                            g_c5505_commit += 1u;\n                            return result;\n                        }\n                        g_c5505_bail += 1u;")
l = l.replace("                                vtop = bv;\n                                p += 1u;\n                                const uint8_t sv =",
              "                                g_c5505_mem_hits += 1u;\n                                vtop = bv;\n                                p += 1u;\n                                const uint8_t sv =")
l = l.replace("                                    vtop = (uint64_t)((uint32_t)mf | (uint32_t)base_reg | add_fl) | ((uint64_t)((uint32_t)wf_val_disp(mf) + add_disp) << 32);\n                                    p += 2u;",
              "                                    g_c5505_mem_steps += 1u;\n                                    vtop = (uint64_t)((uint32_t)mf | (uint32_t)base_reg | add_fl) | ((uint64_t)((uint32_t)wf_val_disp(mf) + add_disp) << 32);\n                                    p += 2u;")
open(lp, "w").write(l)

cp = f"{d}/tools/wavefront/wf_cc.c"
c = open(cp).read()
c = c.replace("                    _exit(0);\n",
              "                    fprintf(stderr, \"C5505_CNT refreshes=%llu mem_hits=%llu mem_steps=%llu enter=%llu commit=%llu bail=%llu\\n\", (unsigned long long)g_c5505_refreshes, (unsigned long long)g_c5505_mem_hits, (unsigned long long)g_c5505_mem_steps, (unsigned long long)g_c5505_enter, (unsigned long long)g_c5505_commit, (unsigned long long)g_c5505_bail);\n                    _exit(0);\n")
open(cp, "w").write(c)
PY

TMP="/dev/shm/c5505_cnt_$$"
mkdir -p "$TMP"
trap 'rm -rf "$TMP"' EXIT

for arm_n in 1 2 3; do
  lbl="pA"; [ "$arm_n" = "2" ] && lbl="pB"; [ "$arm_n" = "3" ] && lbl="pC"
  "$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -DWF_C5505_ARM=$arm_n \
    -I"$WORK/src_p2_cnt/src" "$WORK/src_p2_cnt/tools/wavefront/wf_cc.c" -o "$BIN/cc-cnt-${lbl}"
  echo "=== COMMIT COUNTS: $lbl ===" | tee -a "$RAW/commit_counts.txt"
  echo -n "  sqlite3: " | tee -a "$RAW/commit_counts.txt"
  "$BIN/cc-cnt-${lbl}" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$TMP/sq.o" 2>&1 | tee -a "$RAW/commit_counts.txt"
  echo -n "  raddbg:  " | tee -a "$RAW/commit_counts.txt"
  "$BIN/cc-cnt-${lbl}" "${RADF[@]}" "$RAD/src/raddbg/raddbg_main.c" -o "$TMP/rad.o" 2>&1 | tee -a "$RAW/commit_counts.txt"
done

# ASan + UBSan check on pB (covers both Arm 1 & Arm 2 code paths) and pC on sqlite3 + raddbg!
for arm_n in 2 3; do
  lbl="pB"; [ "$arm_n" = "3" ] && lbl="pC"
  "$CLANG" -O1 -g -march=znver5 -fno-strict-aliasing -fsanitize=address,undefined -fno-sanitize-recover=all -DWF_C5505_ARM=$arm_n \
    -I"$WORK/src_p2/src" "$WORK/src_p2/tools/wavefront/wf_cc.c" -o "$BIN/cc-san-${lbl}"
  echo "=== ASAN+UBSAN $lbl on sqlite3 + lnk ==="
  ASAN_OPTIONS=detect_leaks=0 "$BIN/cc-san-${lbl}" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$TMP/san_sq.o"
  ASAN_OPTIONS=detect_leaks=0 "$BIN/cc-san-${lbl}" "${RADF[@]}" "$RAD/src/linker/lnk.c" -o "$TMP/san_lnk.o"
done
echo "COMMIT_AND_SAN_OK"
