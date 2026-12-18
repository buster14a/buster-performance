#!/usr/bin/env bash
# Stage 6: Test tile-hot backward folding inside wf_flush_and_patch_tile + wf_build_elf forward pass
# vs stock and Step-1-only (#5292) to measure exact L1D-hot ELF_WRITE + ENCODE cycle savings!
set -euo pipefail
export LC_ALL=C

ROOT="$HOME/buster-fast-bench/census-5253-5255-5292"
CL="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
LOCK="$HOME/buster-fast-bench/exclusive.sh"
SQL_DIR="/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite"
RAD_ROOT="$HOME/buster-fast-bench/census-5254-5282-5289/corpora/rad"
RAD_BUILD="$RAD_ROOT/raddebugger/build"

export EXCLUSIVE_OWNER="antigravity-5253-5255-5292"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5292"

HLOG="$ROOT/raw/host_activity.txt"
OUT="$ROOT/raw/perf_5292/tile_hot"
TMP="/dev/shm/wf5292_tile"
rm -rf "$ROOT/src_5292_tile" "$OUT" "$TMP"
mkdir -p "$OUT" "$TMP"
cp -a "$ROOT/src_5292" "$ROOT/src_5292_tile"

python3 - <<'PY'
import pathlib

base = pathlib.Path.home() / "buster-fast-bench/census-5253-5255-5292/src_5292_tile/src/buster/compiler"

# 1. Add tile_reloc_start to WfEngine right after reloc_count (zeroed on engine reset automatically via reloc_count/memset)
p_h = base / "c_wavefront_base.h"
sh = p_h.read_text()
assert "    uint32_t reloc_count;" in sh
sh = sh.replace("    uint32_t reloc_count;", "    uint32_t reloc_count;\n    uint32_t tile_reloc_start;", 1)
p_h.write_text(sh)

# 2. Reset tile_reloc_start = 0 wherever reloc_count = 0 in c_wavefront.c
p_c = base / "c_wavefront.c"
sc = p_c.read_text()
assert "eng->reloc_count = 0u;" in sc
sc = sc.replace("eng->reloc_count = 0u;", "eng->reloc_count = 0u;\n    eng->tile_reloc_start = 0u;")
p_c.write_text(sc)

# 3. Fold tile's newly-emitted backward local .text relocs right inside wf_flush_and_patch_tile while .text is L1D-hot!
p_e = base / "c_wavefront_encode.c"
se = p_e.read_text()
anchor = """        eng->syms[f.sym_idx].value = st;
        eng->syms[f.sym_idx].size = en - st;
    }"""
assert anchor in se
tile_fold = anchor + """
    const uint32_t r_start = eng->tile_reloc_start;
    const uint32_t r_end = eng->reloc_count;
    if (r_end > r_start && eng->text_used >= 4u)
    {
        WfObjReloc* const relocs = eng->relocs;
        const WfObjSym* const syms = eng->syms;
        const uint32_t sym_end = eng->sym_count;
        const uint32_t text_lim = eng->text_used - 4u;
        uint32_t out_pos = r_start;
        for (uint32_t ri = r_start; ri < r_end; ri += 1u)
        {
            const WfObjReloc r = relocs[ri];
            bool folded = false;
            if ((r.type == R_X86_64_PLT32 || r.type == R_X86_64_PC32) &&
                r.sym_idx > 0u && r.sym_idx < sym_end && r.offset <= text_lim)
            {
                const WfObjSym* const s = syms + r.sym_idx;
                if (s->bind == STB_LOCAL && s->shndx == BUSTER_WF_SH_TEXT && s->size != 0u)
                {
                    const int64_t disp = (int64_t)s->value + (int64_t)r.addend - (int64_t)r.offset;
                    if (__builtin_expect(disp >= INT32_MIN && disp <= INT32_MAX, 1))
                    {
                        const int32_t d32 = (int32_t)disp;
                        memcpy(text + r.offset, &d32, 4u);
                        folded = true;
                    }
                }
            }
            if (!folded)
            {
                relocs[out_pos++] = r;
            }
        }
        eng->reloc_count = out_pos;
        eng->tile_reloc_start = out_pos;
    }"""
se = se.replace(anchor, tile_fold, 1)
p_e.write_text(se)
print("Patched src_5292_tile successfully")
PY

diff -u "$ROOT/src_stock/src/buster/compiler/c_wavefront_encode.c" "$ROOT/src_5292_tile/src/buster/compiler/c_wavefront_encode.c" > "$ROOT/scripts/fold_5292_tile_encode.patch" || true

run_snap_locked() {
    local title="$1"; shift
    EXCLUSIVE_TITLE="census s6 #5292 tile-hot: $title" "$LOCK" timeout -k 5 180 bash -c '
      set -euo pipefail
      HLOG="$1"; TITLE="$2"; shift 2
      {
        echo "=== PRE [$TITLE] utc=$(date -u +%FT%TZ) cpu10=$(cat /sys/devices/system/cpu/cpu10/online 2>/dev/null || echo ?) load=$(cat /proc/loadavg) ==="
        ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
      } >> "$HLOG"
      set +e
      "$@"
      rc=$?
      set -e
      {
        echo "=== POST [$TITLE] utc=$(date -u +%FT%TZ) load=$(cat /proc/loadavg) rc=$rc ==="
        ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
      } >> "$HLOG"
      exit "$rc"
    ' _ "$HLOG" "$title" "$@"
    echo "[s6 $(date -u +%H:%M:%S)] DONE: $title"
}

run_snap_locked "build buster-wf-5292-tile + buster-wf-cc-5292-tile" bash -c "
  set -euo pipefail
  cd '$ROOT/src_5292_tile'
  '$CL' -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -Isrc tools/wavefront/wf_driver.c -o '$ROOT/bin/buster-wf-5292-tile' -lm
  '$CL' -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Isrc tools/wavefront/wf_cc.c -o '$ROOT/bin/buster-wf-cc-5292-tile'
"

SQL_FLAGS=(-I"$SQL_DIR" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
RAD_FLAGS=(
  -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES
  -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1
  '-DBUILD_GIT_HASH="5b0d5f6"'
  -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103
  -nostdinc -I../src -I../local
  -I../../headers/gui/freetype2 -I../../headers/gui/libpng16
  -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system
)

# Verify byte-identical .o between 5292 (Step-1-only) and 5292-tile, AND measure --perf-stages 5 + wf_bench --pair!
run_snap_locked "verify bit-identity + perf-stages 5292-tile" bash -c '
  set -euo pipefail
  WF="$1"; WFCC="$2"; WORK="$3"; SQL_DIR="$4"; RAD_BUILD="$5"; TMP="$6"; OUT="$7"
  SQL_FLAGS=(-I"$SQL_DIR" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
  RAD_FLAGS=(
    -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES
    -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1
    "-DBUILD_GIT_HASH=\"5b0d5f6\""
    -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103
    -nostdinc -I../src -I../local
    -I../../headers/gui/freetype2 -I../../headers/gui/libpng16
    -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system
  )
  taskset -c 2 "$WFCC" -c -w "${SQL_FLAGS[@]}" "$SQL_DIR/sqlite3.c" -o "$TMP/s3_t.o"
  taskset -c 2 "$WFCC" -c -w "${SQL_FLAGS[@]}" "$SQL_DIR/shell.c" -o "$TMP/sh_t.o"
  cmp -s "$TMP/s3_t.o" "$WORK/obj_5292/sqlite3.o"
  cmp -s "$TMP/sh_t.o" "$WORK/obj_5292/shell.o"
  (cd "$RAD_BUILD" && taskset -c 2 "$WFCC" -c -w "${RAD_FLAGS[@]}" ../src/radbin/radbin_main.c -o "$TMP/rb_t.o")
  (cd "$RAD_BUILD" && taskset -c 2 "$WFCC" -c -w "${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o "$TMP/rdbg_t.o")
  cmp -s "$TMP/rb_t.o" "$WORK/obj_5292/radbin.o"
  cmp -s "$TMP/rdbg_t.o" "$WORK/obj_5292/raddbg.o"
  echo "TILE_HOT_BIT_IDENTICAL_TO_5292=YES (sqlite3, shell, radbin, raddbg)" > "$OUT/parity.txt"

  taskset -c 2 "$WF" --perf-stages 5 "$SQL_DIR/sqlite3.c" "$TMP/s3_p.o" "${SQL_FLAGS[@]}" > "$OUT/sqlite3_tile.txt"
  taskset -c 2 "$WF" --perf-stages 5 "$SQL_DIR/shell.c" "$TMP/sh_p.o" "${SQL_FLAGS[@]}" > "$OUT/shell_tile.txt"
  (cd "$RAD_BUILD" && taskset -c 2 "$WF" --perf-stages 5 ../src/radbin/radbin_main.c "$TMP/rb_p.o" "${RAD_FLAGS[@]}" > "$OUT/radbin_tile.txt")
  (cd "$RAD_BUILD" && taskset -c 2 "$WF" --perf-stages 5 ../src/linker/lnk.c "$TMP/lnk_p.o" "${RAD_FLAGS[@]}" > "$OUT/lnk_tile.txt")
  (cd "$RAD_BUILD" && taskset -c 2 "$WF" --perf-stages 5 ../src/raddbg/raddbg_main.c "$TMP/rdbg_p.o" "${RAD_FLAGS[@]}" > "$OUT/raddbg_tile.txt")
' _ "$ROOT/bin/buster-wf-5292-tile" "$ROOT/bin/buster-wf-cc-5292-tile" "$ROOT/work" "$SQL_DIR" "$RAD_BUILD" "$TMP" "$OUT"

WFB="$ROOT/bin/wf_bench"
run_snap_locked "pair compile sqlite3 stock vs 5292-tile" "$WFB" --cpu 2 --reps 21 --bytes 9507037 --pair -- \
    stock "$ROOT/bin/buster-wf-cc-stock" -c -w "${SQL_FLAGS[@]}" "$SQL_DIR/sqlite3.c" -o "$TMP/s3_a.o" ::: \
    tile5292 "$ROOT/bin/buster-wf-cc-5292-tile" -c -w "${SQL_FLAGS[@]}" "$SQL_DIR/sqlite3.c" -o "$TMP/s3_b.o" \
    > "$OUT/pair_sqlite3_tile.txt"

run_snap_locked "pair compile raddbg stock vs 5292-tile" "$WFB" --cpu 2 --reps 15 -C "$RAD_BUILD" --pair -- \
    stock "$ROOT/bin/buster-wf-cc-stock" -c -w "${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o "$TMP/rd_a.o" ::: \
    tile5292 "$ROOT/bin/buster-wf-cc-5292-tile" -c -w "${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o "$TMP/rd_b.o" \
    > "$OUT/pair_raddbg_tile.txt"

rm -rf "$TMP"
echo "STAGE 6 COMPLETE"
