#!/usr/bin/env bash
set -euo pipefail
BASE="$HOME/buster-fast-bench/census-5291-wf-watch"
SHM="/dev/shm/census_5291"
CORPUS="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
LUA_SRC="$HOME/buster-fast-bench/census-5321-5287/corpora/lua-5.4.8/src"
RAD_BUILD="$HOME/buster-fast-bench/census-5254-5282-5289/corpora/rad/raddebugger/build"
WB="$BASE/bin/warm_compile_bench"
PC="$BASE/bin/part_c_debounce"
PW="$BASE/bin/perf_wrap"
PF="$BASE/out/perf"
GR="$BASE/out/graph"
EV="cycles:u,cycles:k,instructions:u,minor-faults"

mkdir -p "$SHM/c_out" "$BASE/out/part_c" "$PF"

# Extract exact unit lists for key central headers directly from dep_graph's *_top_rdeps.tsv
python3 - <<PY
import os
gr = os.path.expanduser("~/buster-fast-bench/census-5291-wf-watch/out/graph")
out = os.path.expanduser("~/buster-fast-bench/census-5291-wf-watch/out/part_c")

def dump_hdr_units(rdep_tsv, match_sub, out_txt):
    with open(rdep_tsv) as f:
        next(f)
        for line in f:
            hdr, cnt, csv = line.rstrip("\n").split("\t")
            if hdr.endswith(match_sub):
                units = csv.split(",")
                with open(out_txt, "w") as o:
                    for u in units:
                        o.write(u + "\n")
                print(f"extracted {out_txt}: {len(units)} units for {hdr}")
                return
    raise RuntimeError(f"not found: {match_sub} in {rdep_tsv}")

dump_hdr_units(f"{gr}/lua_mmd_top_rdeps.tsv", "/lua.h", f"{out}/lua_h_units.txt")
dump_hdr_units(f"{gr}/lua_mmd_top_rdeps.tsv", "/llimits.h", f"{out}/lua_llimits_units.txt")
dump_hdr_units(f"{gr}/lua_mmd_top_rdeps.tsv", "/lstate.h", f"{out}/lua_lstate_units.txt")
dump_hdr_units(f"{gr}/musl_md_top_rdeps.tsv", "/include/stdio.h", f"{out}/musl_stdio_units.txt")
dump_hdr_units(f"{gr}/musl_md_top_rdeps.tsv", "/include/errno.h", f"{out}/musl_errno_units.txt")
dump_hdr_units(f"{gr}/musl_md_top_rdeps.tsv", "/include/features.h", f"{out}/musl_features_units.txt")
PY

cat > "$BASE/out/part_c/rad5_units.txt" <<EOF
../src/raddbg/raddbg_main.c
../src/linker/lnk.c
../src/radbin/radbin_main.c
../src/raddbg_server/raddbg_server_main.c
../src/metagen/metagen_main.c
EOF

# 1. Measure real 1c and 8c speculative warm rebuilds for Lua, musl (stdio.h, errno.h, features.h, full), and RAD 5 (base_core.h)
"$BASE/scripts/run_locked.sh" part_c1_lua_and_rad 120 bash -c "
  set -euo pipefail
  LUA_FLAGS=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX)
  RAD_FLAGS=(-w -O0 -g -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES \
    -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 \
    -DBUILD_GIT_HASH=\"\\\"5b0d5f6\\\"\" \
    -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 \
    -nostdinc -I../src -I../local \
    -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 \
    -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)

  echo \"=== C.1 LUA HEADER-EDIT REBUILDS (1c & 8c, RAM-staged & tmpfs-written) ===\"
  \"$PW\" 2   c1_lua33_1c_ram   \"$PF/c1_lua33_1c_ram.json\"   \"$EV\" \"$WB\" batch-warm lua_h_1c_ram     1 15 - -                \"$BASE/out/part_c/lua_h_units.txt\"       \"$BASE/out/part_c/lua_pertu.tsv\" 0 \"\${LUA_FLAGS[@]}\"
  \"$PW\" 0-7 c1_lua33_8c_ram   \"$PF/c1_lua33_8c_ram.json\"   \"$EV\" \"$WB\" batch-warm lua_h_8c_ram     8 15 - -                \"$BASE/out/part_c/lua_h_units.txt\"       - 0 \"\${LUA_FLAGS[@]}\"
  \"$PW\" 2   c1_lua33_1c_tmpfs \"$PF/c1_lua33_1c_tmpfs.json\" \"$EV\" \"$WB\" batch-warm lua_h_1c_tmpfs   1 15 - \"$SHM/c_out/lua\" \"$BASE/out/part_c/lua_h_units.txt\"       - 0 \"\${LUA_FLAGS[@]}\"
  \"$PW\" 0-7 c1_lua33_8c_tmpfs \"$PF/c1_lua33_8c_tmpfs.json\" \"$EV\" \"$WB\" batch-warm lua_h_8c_tmpfs   8 15 - \"$SHM/c_out/lua\" \"$BASE/out/part_c/lua_h_units.txt\"       - 0 \"\${LUA_FLAGS[@]}\"
  \"$PW\" 2   c1_lua_llim_1c    \"$PF/c1_lua_llim_1c.json\"    \"$EV\" \"$WB\" batch-warm lua_llimits_1c   1 15 - -                \"$BASE/out/part_c/lua_llimits_units.txt\" - 0 \"\${LUA_FLAGS[@]}\"
  \"$PW\" 0-7 c1_lua_llim_8c    \"$PF/c1_lua_llim_8c.json\"    \"$EV\" \"$WB\" batch-warm lua_llimits_8c   8 15 - -                \"$BASE/out/part_c/lua_llimits_units.txt\" - 0 \"\${LUA_FLAGS[@]}\"
  \"$PW\" 2   c1_lua_lst_1c     \"$PF/c1_lua_lst_1c.json\"     \"$EV\" \"$WB\" batch-warm lua_lstate_1c    1 15 - -                \"$BASE/out/part_c/lua_lstate_units.txt\"  - 0 \"\${LUA_FLAGS[@]}\"
  \"$PW\" 0-7 c1_lua_lst_8c     \"$PF/c1_lua_lst_8c.json\"     \"$EV\" \"$WB\" batch-warm lua_lstate_8c    8 15 - -                \"$BASE/out/part_c/lua_lstate_units.txt\"  - 0 \"\${LUA_FLAGS[@]}\"

  echo \"=== C.1 RAD 5 PROGRAMS (base_core.h -> 5/5 programs, 1c & 8c) ===\"
  \"$PW\" 2   c1_rad5_1c_ram    \"$PF/c1_rad5_1c_ram.json\"    \"$EV\" \"$WB\" batch-warm rad5_base_1c_ram 1  7 \"$RAD_BUILD\" -                \"$BASE/out/part_c/rad5_units.txt\" \"$BASE/out/part_c/rad5_pertu.tsv\" 0 \"\${RAD_FLAGS[@]}\"
  \"$PW\" 0-7 c1_rad5_8c_ram    \"$PF/c1_rad5_8c_ram.json\"    \"$EV\" \"$WB\" batch-warm rad5_base_8c_ram 8  7 \"$RAD_BUILD\" -                \"$BASE/out/part_c/rad5_units.txt\" - 0 \"\${RAD_FLAGS[@]}\"
  \"$PW\" 0-7 c1_rad5_8c_tmpfs  \"$PF/c1_rad5_8c_tmpfs.json\"  \"$EV\" \"$WB\" batch-warm rad5_base_8c_o   8  7 \"$RAD_BUILD\" \"$SHM/c_out/rad\" \"$BASE/out/part_c/rad5_units.txt\" - 0 \"\${RAD_FLAGS[@]}\"

  echo \"=== C.2 LIVE ABORT-ON-SAVE OVERSHOOT (RAD 5 8c abort@2ms, Lua 33 1c abort@1ms) ===\"
  \"$WB\" batch-warm rad5_8c_abort_2ms  8 7  \"$RAD_BUILD\" - \"$BASE/out/part_c/rad5_units.txt\"  - 2.0 \"\${RAD_FLAGS[@]}\"
  \"$WB\" batch-warm lua33_1c_abort_1ms 1 11 -              - \"$BASE/out/part_c/lua_h_units.txt\" - 1.0 \"\${LUA_FLAGS[@]}\"
" | tee "$BASE/out/part_c1_lua_rad.log"

# 2. Measure real 1c and 8c speculative warm rebuilds for musl (stdio.h, errno.h, features.h, full 1336) + live abort
"$BASE/scripts/run_locked.sh" part_c2_musl 120 bash -c "
  set -euo pipefail
  MUSL_FLAGS=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
    -I\"$CORPUS/libc/musl/arch/x86_64\" \
    -I\"$CORPUS/libc/musl/arch/generic\" \
    -I\"$CORPUS/musl-generated/obj/src/internal\" \
    -I\"$CORPUS/libc/musl/src/include\" \
    -I\"$CORPUS/libc/musl/src/internal\" \
    -I\"$CORPUS/musl-generated/obj/include\" \
    -I\"$CORPUS/libc/musl/include\")

  echo \"=== C.1 MUSL HEADER-EDIT REBUILDS (stdio.h 367, errno.h 618, features.h 1317, full 1336) ===\"
  \"$PW\" 2   c2_musl_stdio_1c    \"$PF/c2_musl_stdio_1c.json\"    \"$EV\" \"$WB\" batch-warm musl_stdio_1c_ram    1 11 - -                 \"$BASE/out/part_c/musl_stdio_units.txt\"    - 0 \"\${MUSL_FLAGS[@]}\"
  \"$PW\" 0-7 c2_musl_stdio_8c    \"$PF/c2_musl_stdio_8c.json\"    \"$EV\" \"$WB\" batch-warm musl_stdio_8c_ram    8 11 - -                 \"$BASE/out/part_c/musl_stdio_units.txt\"    - 0 \"\${MUSL_FLAGS[@]}\"
  \"$PW\" 2   c2_musl_errno_1c    \"$PF/c2_musl_errno_1c.json\"    \"$EV\" \"$WB\" batch-warm musl_errno_1c_ram    1  9 - -                 \"$BASE/out/part_c/musl_errno_units.txt\"    - 0 \"\${MUSL_FLAGS[@]}\"
  \"$PW\" 0-7 c2_musl_errno_8c    \"$PF/c2_musl_errno_8c.json\"    \"$EV\" \"$WB\" batch-warm musl_errno_8c_ram    8  9 - -                 \"$BASE/out/part_c/musl_errno_units.txt\"    - 0 \"\${MUSL_FLAGS[@]}\"
  \"$PW\" 2   c2_musl_feat_1c     \"$PF/c2_musl_feat_1c.json\"     \"$EV\" \"$WB\" batch-warm musl_feat_1c_ram     1  9 - -                 \"$BASE/out/part_c/musl_features_units.txt\" - 0 \"\${MUSL_FLAGS[@]}\"
  \"$PW\" 0-7 c2_musl_feat_8c     \"$PF/c2_musl_feat_8c.json\"     \"$EV\" \"$WB\" batch-warm musl_feat_8c_ram     8  9 - -                 \"$BASE/out/part_c/musl_features_units.txt\" - 0 \"\${MUSL_FLAGS[@]}\"
  \"$PW\" 2   c2_musl_all_1c_ram  \"$PF/c2_musl_all_1c_ram.json\"  \"$EV\" \"$WB\" batch-warm musl_all_1c_ram      1  9 - -                 \"$BASE/depfiles/musl_files.txt\"            \"$BASE/out/part_c/musl_pertu.tsv\" 0 \"\${MUSL_FLAGS[@]}\"
  \"$PW\" 0-7 c2_musl_all_8c_ram  \"$PF/c2_musl_all_8c_ram.json\"  \"$EV\" \"$WB\" batch-warm musl_all_8c_ram      8  9 - -                 \"$BASE/depfiles/musl_files.txt\"            - 0 \"\${MUSL_FLAGS[@]}\"
  \"$PW\" 0-7 c2_musl_all_8c_o    \"$PF/c2_musl_all_8c_o.json\"    \"$EV\" \"$WB\" batch-warm musl_all_8c_tmpfs    8  9 - \"$SHM/c_out/musl\" \"$BASE/depfiles/musl_files.txt\"            - 0 \"\${MUSL_FLAGS[@]}\"

  echo \"=== C.2 LIVE ABORT-ON-SAVE OVERSHOOT (musl features.h 1c abort@5ms, 8c abort@2ms) ===\"
  \"$WB\" batch-warm musl_feat_1c_abort_5ms 1 9 - - \"$BASE/out/part_c/musl_features_units.txt\" - 5.0 \"\${MUSL_FLAGS[@]}\"
  \"$WB\" batch-warm musl_feat_8c_abort_2ms 8 9 - - \"$BASE/out/part_c/musl_features_units.txt\" - 2.0 \"\${MUSL_FLAGS[@]}\"
" | tee "$BASE/out/part_c2_musl.log"

# 3. perf record sampling hygiene verification (PERF_RECORD_THROTTLE == 0, Total Lost Samples == 0)
"$BASE/scripts/run_locked.sh" part_c3_perf_record_throttle 60 bash -c "
  set -euo pipefail
  MUSL_FLAGS=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
    -I\"$CORPUS/libc/musl/arch/x86_64\" \
    -I\"$CORPUS/libc/musl/arch/generic\" \
    -I\"$CORPUS/musl-generated/obj/src/internal\" \
    -I\"$CORPUS/libc/musl/src/include\" \
    -I\"$CORPUS/libc/musl/src/internal\" \
    -I\"$CORPUS/musl-generated/obj/include\" \
    -I\"$CORPUS/libc/musl/include\")
  perf record -C 0-7 -c 500000 -e cycles:u,cycles:k -o \"$SHM/c3_musl_8c.perf.data\" -- \
    \"$WB\" batch-warm musl_perf_rec_8c 8 20 - - \"$BASE/depfiles/musl_files.txt\" - 0 \"\${MUSL_FLAGS[@]}\"
  perf report -i \"$SHM/c3_musl_8c.perf.data\" --header-only > \"$BASE/out/perf_record_header.txt\"
  perf report -i \"$SHM/c3_musl_8c.perf.data\" --stats > \"$BASE/out/perf_record_stats.txt\"
  grep -E \"THROTTLE|LOST|TOTAL|SAMPLE\" \"$BASE/out/perf_record_stats.txt\" | tee \"$BASE/out/perf_record_throttle_check.txt\"
  rm -f \"$SHM/c3_musl_8c.perf.data\"
" | tee "$BASE/out/part_c3_perf_record.log"
