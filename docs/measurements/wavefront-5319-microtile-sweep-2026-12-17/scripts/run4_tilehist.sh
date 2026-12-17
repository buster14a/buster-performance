#!/usr/bin/env bash
set -euo pipefail
BASE="$HOME/buster-fast-bench/5319-agy"
REPO="$BASE/repo"
OUT="$BASE/out"
source "$BASE/scripts/corp.sh"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"

TH="$BASE/tilehist_work"
rm -rf "$TH"
mkdir -p "$TH/src/buster/compiler" "$TH/tools/wavefront"
cp -a "$REPO/src/buster/compiler/." "$TH/src/buster/compiler/"
cp -a "$REPO/tools/wavefront/." "$TH/tools/wavefront/"

python3 - "$TH/src/buster/compiler/c_wavefront.c" "$TH/tools/wavefront/wf_driver.c" <<'PY'
import sys

cw_path, drv_path = sys.argv[1], sys.argv[2]
cw = open(cw_path).read()

hook_decl = """
#ifdef BUSTER_WF_TILEHIST
typedef struct WfTileHist {
    uint64_t units;
    uint64_t tiles_total;
    uint64_t tiles_gt_base;
    uint64_t tiles_ext_zero;
    uint64_t tiles_rem_move;
    uint64_t toks_lowered;
    uint64_t toks_in_gt_base;
    uint64_t toks_moved_rem;
    uint64_t max_lower_end;
    uint64_t lbkt[8]; /* <=2K, 2-4K, 4-8K, 8-16K, 16-24K, 24-48K, 48-64K, >64K */
    uint64_t lbkt_toks[8];
    uint64_t raw_chunks;
    uint64_t raw_dir_stops;
    uint64_t raw_toks_total;
    uint64_t max_raw_chunk;
    uint64_t rbkt[8];
    uint64_t rbkt_toks[8];
} WfTileHist;
static WfTileHist g_th;
static uint32_t wf_th_bkt(uint32_t v) {
    if (v <= 2048u) return 0u;
    if (v <= 4096u) return 1u;
    if (v <= 8192u) return 2u;
    if (v <= 16384u) return 3u;
    if (v <= 24576u) return 4u;
    if (v <= 49152u) return 5u;
    if (v <= 65536u) return 6u;
    return 7u;
}
#endif
"""

marker1 = "static bool wf_compile_memory(WfEngine* eng, bool timed)"
pos1 = cw.index(marker1)
head, tail = cw[:pos1], cw[pos1:]

m_prep = "    wf_prepare_unit_cold(eng);"
assert m_prep in tail
tail = tail.replace(m_prep, m_prep + "\n#ifdef BUSTER_WF_TILEHIST\n    g_th.units += 1u;\n#endif", 1)

m_raw = "            if (use_raw ? (raw_end > 0u) : (n > fill))"
assert m_raw in tail
raw_hook = """#ifdef BUSTER_WF_TILEHIST
            {
                const uint32_t rc = use_raw ? raw_end : (n > fill ? (n - fill) : 0u);
                if (rc > 0u) {
                    const uint32_t rb = wf_th_bkt(rc);
                    g_th.raw_chunks += 1u;
                    g_th.raw_toks_total += rc;
                    g_th.rbkt[rb] += 1u;
                    g_th.rbkt_toks[rb] += rc;
                    if (rc > g_th.max_raw_chunk) g_th.max_raw_chunk = rc;
                }
                if (eng->lex_stopped_at_dir) g_th.raw_dir_stops += 1u;
            }
#endif
"""
tail = tail.replace(m_raw, raw_hook + m_raw, 1)

m_st = "        wf_structure_tile(eng);"
assert m_st in tail
st_hook = """#ifdef BUSTER_WF_TILEHIST
        {
            const uint32_t lb = wf_th_bkt(lower_end);
            g_th.tiles_total += 1u;
            g_th.toks_lowered += lower_end;
            g_th.lbkt[lb] += 1u;
            g_th.lbkt_toks[lb] += lower_end;
            if (lower_end > g_th.max_lower_end) g_th.max_lower_end = lower_end;
            if (lower_end > base_target) {
                g_th.tiles_gt_base += 1u;
                g_th.toks_in_gt_base += lower_end;
            }
        }
#endif
"""
tail = tail.replace(m_st, st_hook + m_st, 1)

m_ext = "cur_target = (fill + 16384u < defer_cap) ? (fill + 16384u) : defer_cap;"
assert m_ext in tail
tail = tail.replace(m_ext, m_ext + "\n#ifdef BUSTER_WF_TILEHIST\n                    g_th.tiles_ext_zero += 1u;\n#endif", 1)

m_rem = "memmove(tile->kind, tile->kind + consumed, rem_lower);"
assert m_rem in tail
tail = tail.replace(m_rem, "#ifdef BUSTER_WF_TILEHIST\n                g_th.tiles_rem_move += 1u;\n                g_th.toks_moved_rem += rem_lower;\n#endif\n                " + m_rem, 1)

open(cw_path, "w").write(head + hook_decl + "\n" + tail)

drv = open(drv_path).read()
m_drv = "fflush(stdout);\n                                                                        _exit(0);"
idx2 = drv.rfind(m_drv)
assert idx2 != -1
print_hook = """#ifdef BUSTER_WF_TILEHIST
    if (g_th.units > 0u) {
        fprintf(stderr,
            "TILEHIST units=%llu tiles=%llu gt_base=%llu ext_zero=%llu rem_move=%llu "
            "toks_low=%llu toks_gt_base=%llu toks_moved=%llu max_low=%llu "
            "lbkt=[%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu] "
            "ltoks=[%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu] "
            "raw_chunks=%llu dir_stops=%llu raw_toks=%llu max_raw=%llu "
            "rbkt=[%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu] "
            "rtoks=[%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu]\\n",
            (unsigned long long)g_th.units,
            (unsigned long long)g_th.tiles_total,
            (unsigned long long)g_th.tiles_gt_base,
            (unsigned long long)g_th.tiles_ext_zero,
            (unsigned long long)g_th.tiles_rem_move,
            (unsigned long long)g_th.toks_lowered,
            (unsigned long long)g_th.toks_in_gt_base,
            (unsigned long long)g_th.toks_moved_rem,
            (unsigned long long)g_th.max_lower_end,
            (unsigned long long)g_th.lbkt[0], (unsigned long long)g_th.lbkt[1],
            (unsigned long long)g_th.lbkt[2], (unsigned long long)g_th.lbkt[3],
            (unsigned long long)g_th.lbkt[4], (unsigned long long)g_th.lbkt[5],
            (unsigned long long)g_th.lbkt[6], (unsigned long long)g_th.lbkt[7],
            (unsigned long long)g_th.lbkt_toks[0], (unsigned long long)g_th.lbkt_toks[1],
            (unsigned long long)g_th.lbkt_toks[2], (unsigned long long)g_th.lbkt_toks[3],
            (unsigned long long)g_th.lbkt_toks[4], (unsigned long long)g_th.lbkt_toks[5],
            (unsigned long long)g_th.lbkt_toks[6], (unsigned long long)g_th.lbkt_toks[7],
            (unsigned long long)g_th.raw_chunks,
            (unsigned long long)g_th.raw_dir_stops,
            (unsigned long long)g_th.raw_toks_total,
            (unsigned long long)g_th.max_raw_chunk,
            (unsigned long long)g_th.rbkt[0], (unsigned long long)g_th.rbkt[1],
            (unsigned long long)g_th.rbkt[2], (unsigned long long)g_th.rbkt[3],
            (unsigned long long)g_th.rbkt[4], (unsigned long long)g_th.rbkt[5],
            (unsigned long long)g_th.rbkt[6], (unsigned long long)g_th.rbkt[7],
            (unsigned long long)g_th.rbkt_toks[0], (unsigned long long)g_th.rbkt_toks[1],
            (unsigned long long)g_th.rbkt_toks[2], (unsigned long long)g_th.rbkt_toks[3],
            (unsigned long long)g_th.rbkt_toks[4], (unsigned long long)g_th.rbkt_toks[5],
            (unsigned long long)g_th.rbkt_toks[6], (unsigned long long)g_th.rbkt_toks[7]);
    }
#endif
"""
drv = drv[:idx2] + print_hook + drv[idx2:]
open(drv_path, "w").write(drv)
PY

"$CLANG" -O3 -march=znver5 -fno-strict-aliasing -DBUSTER_WF_TILEHIST=1 -I"$TH/src" "$TH/tools/wavefront/wf_driver.c" -o "$TH/buster-wf-tilehist" -lm

TMP="/dev/shm/wf5319_th"
rm -rf "$TMP"
mkdir -p "$TMP"
trap 'rm -rf "$TMP"' EXIT

{
  log_load "tilehist_start"
  for c in sqlite raddbg radbin lnk lua musl; do
    echo "=== corpus: $c ==="
    for T in "${TARGETS[@]}"; do
      args_cc_for "$c" "$TMP/$c"
      printf "T=%-5s " "$T"
      (cd "$RUNDIR" && "$TH/buster-wf-tilehist" --no-write --tile-target "$T" "${ARGS[@]}") 2>&1
    done
  done
  log_load "tilehist_end"
} | tee "$OUT/tile_histogram.txt"
