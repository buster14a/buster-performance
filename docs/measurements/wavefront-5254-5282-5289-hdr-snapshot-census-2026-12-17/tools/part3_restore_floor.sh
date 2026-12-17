#!/usr/bin/env bash
set -euo pipefail

DIR="$HOME/buster-fast-bench/census-5254-5282-5289"
FLOOR="$DIR/bin/bench_restore_floor"
RES="$DIR/results"
TMP="/dev/shm/wf_5254_floor_$$"

mkdir -p "$RES" "$TMP/lists" "$TMP/snaps"
trap 'rm -rf "$TMP"' EXIT

EXCL_ENV=(
  EXCLUSIVE_OWNER=agy-5254-census
  EXCLUSIVE_TITLE="Wavefront #5254/#5282/#5289 Part 3 restore floor (CPU 2)"
  EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5254"
)

# 1. Generate exact deduplicated live header path lists & exact-size non-zero binary snapshots on tmpfs (/dev/shm)
python3 - "$DIR" "$TMP" << "PY"
import os, sys, csv

base, tmp = sys.argv[1], sys.argv[2]
hdr_dir = os.path.join(base, "results", "hdrlists")
old_prefix = os.path.expanduser("~/buster-fast-bench/wf-ceiling-agy/corpora")
new_prefix = os.path.join(base, "corpora")

def remap(p):
    if p.startswith(old_prefix):
        p = new_prefix + p[len(old_prefix):]
    p = p.replace("/corpora/lua/lua-5.4.8/", "/corpora/lua-5.4.8/")
    return p

def write_list(name, paths):
    missing = [p for p in paths if not os.path.exists(p)]
    if missing:
        sys.exit(f"ERROR: {len(missing)} missing headers for {name}, e.g. {missing[0]}")
    out = os.path.join(tmp, "lists", f"{name}.list")
    with open(out, "w") as f:
        for p in paths:
            f.write(p + "\n")
    print(f"list {name:18s}: {len(paths):4d} live paths verified")

# Single-TU corpora
for cname in ["stdio_main", "sqlite3", "shell", "raddbg", "radbin", "lnk"]:
    seen = set()
    paths = []
    with open(os.path.join(hdr_dir, f"{cname}.tsv")) as f:
        for line in f:
            parts = line.rstrip("\n").split("\t")
            if len(parts) < 2: continue
            p = remap(parts[1])
            if p not in seen:
                seen.add(p)
                paths.append(p)
    write_list(cname, paths)

# Multi-unit representative units (median, p90, max)
for cname, reps in [
    ("lua33", [("lua33_med", "lstring"), ("lua33_p90", "ltable"), ("lua33_max", "lvm")]),
    ("musl1336", [("musl_med", "conj"), ("musl_p90", "pthread_setspecific"), ("musl_max", "aio")]),
]:
    by_u = {}
    with open(os.path.join(hdr_dir, f"{cname}.tsv")) as f:
        for line in f:
            parts = line.rstrip("\n").split("\t")
            if len(parts) < 2: continue
            u, p = parts[0], remap(parts[1])
            by_u.setdefault(u, []).append(p)
    for tag, u in reps:
        seen = set()
        paths = []
        for p in by_u[u]:
            if p not in seen:
                seen.add(p)
                paths.append(p)
        write_list(tag, paths)

# Write exact-byte non-zero snapshot files on /dev/shm (tmpfs)
# Sizes directly match Measurement 2 exact serialized footprints (delta-over-baked, packed, direct-mmap)
snaps = {
    # stdio_main (29 hdrs)
    "stdio_5282_delta":    64000,
    "stdio_5254_delta":    76000,
    "stdio_5254_pk":      100184,
    "stdio_5254_mm":     1270780,
    # sqlite3 (157 hdrs)
    "sqlite3_5282":       483420,
    "sqlite3_5254_noh":   584463,
    "sqlite3_5254_pk":    779007,
    "sqlite3_5254_mm":   2852875,
    # shell (162 hdrs)
    "shell_5282":         565315,
    "shell_5254_noh":     528474,
    "shell_5254_pk":      688866,
    "shell_5254_mm":     2799526,
    # raddbg (587 hdrs)
    "raddbg_5282":       6022298,
    "raddbg_5254_noh":   7503821,
    "raddbg_5254_pk":    9202477,
    "raddbg_5254_mm":   13848841,
    # radbin (430 hdrs)
    "radbin_5282":       3257756,
    "radbin_5254_noh":   5039045,
    "radbin_5254_pk":    5915853,
    "radbin_5254_mm":   11263229,
    # lnk (451 hdrs)
    "lnk_5282":          3094103,
    "lnk_5254_noh":      4871622,
    "lnk_5254_pk":       5666110,
    "lnk_5254_mm":      11090842,
    # lua33 median (88 hdrs) / p90 (100) / max (124)
    "lua_med_5282":       232546,
    "lua_med_5254_pk":    282264,
    "lua_med_5254_mm":   1425972,
    "lua_max_5254_pk":    477184,
    # musl1336 median (13 hdrs) / p90 (35) / max (47)
    "musl_med_5282_d":     69000,
    "musl_med_5254_d":     85000,
    "musl_med_5254_pk":   109558,
    "musl_med_5254_mm":  1282950,
    "musl_p90_5254_pk":   341197,
    "musl_max_5254_pk":   799539,
}

# Deterministic non-zero 4KB pattern (prevents KSM/zero-page deduplication artifacts)
chunk = bytes((i * 131 + 17) & 0xff for i in range(65536))
for name, sz in snaps.items():
    p = os.path.join(tmp, "snaps", f"{name}.bin")
    with open(p, "wb") as f:
        rem = sz
        while rem > 0:
            w = min(rem, len(chunk))
            f.write(chunk[:w])
            rem -= w
print(f"created {len(snaps)} non-zero tmpfs snapshot files in {tmp}/snaps")
PY

OUT="$RES/restore_floor_raw.tsv"
LOG="$RES/restore_floor.log"
rm -f "$OUT" "$LOG"
printf 'corpus\tcase\tmode\tnpaths\tsnap_sz\tcow_pages\twall_ns\tcyc_u\tcyc_k\tcyc_tot\tins_u\tmin_flt\trun_pct\n' > "$OUT"

run_floor_group() {
  local grp="$1"; local reps="$2"; shift 2
  echo "=== FLOOR GROUP [$grp, reps=$reps] ===" | tee -a "$LOG"
  env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
    set -euo pipefail
    FLOOR="$1"; OUT="$2"; GRP="$3"; REPS="$4"; shift 4
    echo "[pre] loadavg=$(cat /proc/loadavg)"
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
    while [ "$#" -gt 0 ]; do
      spec="$1"; shift
      IFS="|" read -r cname mode arg1 arg2 arg3 <<< "$spec"
      # 1 untimed warmup
      if [ -n "${arg3:-}" ]; then
        taskset -c 2 "$FLOOR" "$mode" "$arg1" "$arg2" "$arg3" > /dev/null
      elif [ -n "${arg2:-}" ]; then
        taskset -c 2 "$FLOOR" "$mode" "$arg1" "$arg2" > /dev/null
      else
        taskset -c 2 "$FLOOR" "$mode" "$arg1" > /dev/null
      fi
      for r in $(seq 1 "$REPS"); do
        if [ -n "${arg3:-}" ]; then
          row=$(taskset -c 2 "$FLOOR" "$mode" "$arg1" "$arg2" "$arg3")
        elif [ -n "${arg2:-}" ]; then
          row=$(taskset -c 2 "$FLOOR" "$mode" "$arg1" "$arg2")
        else
          row=$(taskset -c 2 "$FLOOR" "$mode" "$arg1")
        fi
        printf "%s\t%s\t%s\n" "$GRP" "$cname" "$row" >> "$OUT"
      done
    done
    echo "[post] loadavg=$(cat /proc/loadavg)"
  ' _ "$FLOOR" "$OUT" "$grp" "$reps" "$@" 2>&1 | tee -a "$LOG"
}

L="$TMP/lists"
S="$TMP/snaps"

# 1. stdio_main
run_floor_group stdio_main 25 \
  "statx_29|statx|$L/stdio_main.list" \
  "5282_d_mmap0|mmap_pop|$S/stdio_5282_delta.bin|0" \
  "5282_d_read|read_prepop|$S/stdio_5282_delta.bin" \
  "5254_d_mmap0|mmap_pop|$S/stdio_5254_delta.bin|0" \
  "5254_d_read|read_prepop|$S/stdio_5254_delta.bin" \
  "5254_pk_mmap0|mmap_pop|$S/stdio_5254_pk.bin|0" \
  "5254_pk_mmap_lazy|mmap_lazy|$S/stdio_5254_pk.bin" \
  "5254_pk_read_cold|read_cold|$S/stdio_5254_pk.bin" \
  "5254_pk_read_pre|read_prepop|$S/stdio_5254_pk.bin" \
  "5254_pk_read_cpy|read_prepop_memcpy|$S/stdio_5254_pk.bin" \
  "5254_mm_mmap0|mmap_pop|$S/stdio_5254_mm.bin|0" \
  "5254_mm_mmap_cow8|mmap_pop|$S/stdio_5254_mm.bin|8" \
  "5254_mm_read_pre|read_prepop|$S/stdio_5254_mm.bin" \
  "comb_pk_mmap|combined_mmap|$L/stdio_main.list|$S/stdio_5254_pk.bin|0" \
  "comb_pk_read|combined_read|$L/stdio_main.list|$S/stdio_5254_pk.bin" \
  "comb_mm_mmap_cow8|combined_mmap|$L/stdio_main.list|$S/stdio_5254_mm.bin|8"

# 2. sqlite3
run_floor_group sqlite3 21 \
  "statx_157|statx|$L/sqlite3.list" \
  "5282_mmap0|mmap_pop|$S/sqlite3_5282.bin|0" \
  "5282_read_pre|read_prepop|$S/sqlite3_5282.bin" \
  "5254_pk_mmap0|mmap_pop|$S/sqlite3_5254_pk.bin|0" \
  "5254_pk_read_cold|read_cold|$S/sqlite3_5254_pk.bin" \
  "5254_pk_read_pre|read_prepop|$S/sqlite3_5254_pk.bin" \
  "5254_pk_read_cpy|read_prepop_memcpy|$S/sqlite3_5254_pk.bin" \
  "5254_mm_mmap0|mmap_pop|$S/sqlite3_5254_mm.bin|0" \
  "5254_mm_mmap_cow64|mmap_pop|$S/sqlite3_5254_mm.bin|64" \
  "5254_mm_read_pre|read_prepop|$S/sqlite3_5254_mm.bin" \
  "comb_pk_mmap|combined_mmap|$L/sqlite3.list|$S/sqlite3_5254_pk.bin|0" \
  "comb_pk_read|combined_read|$L/sqlite3.list|$S/sqlite3_5254_pk.bin" \
  "comb_mm_mmap_cow64|combined_mmap|$L/sqlite3.list|$S/sqlite3_5254_mm.bin|64"

# 3. shell
run_floor_group shell 21 \
  "statx_162|statx|$L/shell.list" \
  "5282_mmap0|mmap_pop|$S/shell_5282.bin|0" \
  "5282_read_pre|read_prepop|$S/shell_5282.bin" \
  "5254_pk_mmap0|mmap_pop|$S/shell_5254_pk.bin|0" \
  "5254_pk_read_cold|read_cold|$S/shell_5254_pk.bin" \
  "5254_pk_read_pre|read_prepop|$S/shell_5254_pk.bin" \
  "5254_pk_read_cpy|read_prepop_memcpy|$S/shell_5254_pk.bin" \
  "5254_mm_mmap0|mmap_pop|$S/shell_5254_mm.bin|0" \
  "5254_mm_mmap_cow64|mmap_pop|$S/shell_5254_mm.bin|64" \
  "5254_mm_read_pre|read_prepop|$S/shell_5254_mm.bin" \
  "comb_pk_mmap|combined_mmap|$L/shell.list|$S/shell_5254_pk.bin|0" \
  "comb_pk_read|combined_read|$L/shell.list|$S/shell_5254_pk.bin" \
  "comb_mm_mmap_cow64|combined_mmap|$L/shell.list|$S/shell_5254_mm.bin|64"

# 4. raddbg
run_floor_group raddbg 15 \
  "statx_587|statx|$L/raddbg.list" \
  "5282_mmap0|mmap_pop|$S/raddbg_5282.bin|0" \
  "5282_read_pre|read_prepop|$S/raddbg_5282.bin" \
  "5254_noh_mmap0|mmap_pop|$S/raddbg_5254_noh.bin|0" \
  "5254_pk_mmap0|mmap_pop|$S/raddbg_5254_pk.bin|0" \
  "5254_pk_mmap_lazy|mmap_lazy|$S/raddbg_5254_pk.bin" \
  "5254_pk_read_cold|read_cold|$S/raddbg_5254_pk.bin" \
  "5254_pk_read_pre|read_prepop|$S/raddbg_5254_pk.bin" \
  "5254_pk_read_cpy|read_prepop_memcpy|$S/raddbg_5254_pk.bin" \
  "5254_mm_mmap0|mmap_pop|$S/raddbg_5254_mm.bin|0" \
  "5254_mm_mmap_cow512|mmap_pop|$S/raddbg_5254_mm.bin|512" \
  "5254_mm_read_pre|read_prepop|$S/raddbg_5254_mm.bin" \
  "comb_pk_mmap|combined_mmap|$L/raddbg.list|$S/raddbg_5254_pk.bin|0" \
  "comb_pk_read|combined_read|$L/raddbg.list|$S/raddbg_5254_pk.bin" \
  "comb_mm_mmap_cow512|combined_mmap|$L/raddbg.list|$S/raddbg_5254_mm.bin|512"

# 5. radbin
run_floor_group radbin 15 \
  "statx_430|statx|$L/radbin.list" \
  "5282_mmap0|mmap_pop|$S/radbin_5282.bin|0" \
  "5282_read_pre|read_prepop|$S/radbin_5282.bin" \
  "5254_pk_mmap0|mmap_pop|$S/radbin_5254_pk.bin|0" \
  "5254_pk_read_cold|read_cold|$S/radbin_5254_pk.bin" \
  "5254_pk_read_pre|read_prepop|$S/radbin_5254_pk.bin" \
  "5254_pk_read_cpy|read_prepop_memcpy|$S/radbin_5254_pk.bin" \
  "5254_mm_mmap0|mmap_pop|$S/radbin_5254_mm.bin|0" \
  "5254_mm_mmap_cow256|mmap_pop|$S/radbin_5254_mm.bin|256" \
  "5254_mm_read_pre|read_prepop|$S/radbin_5254_mm.bin" \
  "comb_pk_mmap|combined_mmap|$L/radbin.list|$S/radbin_5254_pk.bin|0" \
  "comb_pk_read|combined_read|$L/radbin.list|$S/radbin_5254_pk.bin" \
  "comb_mm_mmap_cow256|combined_mmap|$L/radbin.list|$S/radbin_5254_mm.bin|256"

# 6. lnk
run_floor_group lnk 15 \
  "statx_451|statx|$L/lnk.list" \
  "5282_mmap0|mmap_pop|$S/lnk_5282.bin|0" \
  "5282_read_pre|read_prepop|$S/lnk_5282.bin" \
  "5254_pk_mmap0|mmap_pop|$S/lnk_5254_pk.bin|0" \
  "5254_pk_read_cold|read_cold|$S/lnk_5254_pk.bin" \
  "5254_pk_read_pre|read_prepop|$S/lnk_5254_pk.bin" \
  "5254_pk_read_cpy|read_prepop_memcpy|$S/lnk_5254_pk.bin" \
  "5254_mm_mmap0|mmap_pop|$S/lnk_5254_mm.bin|0" \
  "5254_mm_mmap_cow256|mmap_pop|$S/lnk_5254_mm.bin|256" \
  "5254_mm_read_pre|read_prepop|$S/lnk_5254_mm.bin" \
  "comb_pk_mmap|combined_mmap|$L/lnk.list|$S/lnk_5254_pk.bin|0" \
  "comb_pk_read|combined_read|$L/lnk.list|$S/lnk_5254_pk.bin" \
  "comb_mm_mmap_cow256|combined_mmap|$L/lnk.list|$S/lnk_5254_mm.bin|256"

# 7. lua33 (median, p90, max)
run_floor_group lua33 21 \
  "statx_med_88|statx|$L/lua33_med.list" \
  "statx_p90_100|statx|$L/lua33_p90.list" \
  "statx_max_124|statx|$L/lua33_max.list" \
  "med_5282_mmap0|mmap_pop|$S/lua_med_5282.bin|0" \
  "med_5282_read|read_prepop|$S/lua_med_5282.bin" \
  "med_5254_pk_mmap0|mmap_pop|$S/lua_med_5254_pk.bin|0" \
  "med_5254_pk_read_cold|read_cold|$S/lua_med_5254_pk.bin" \
  "med_5254_pk_read_pre|read_prepop|$S/lua_med_5254_pk.bin" \
  "med_5254_pk_read_cpy|read_prepop_memcpy|$S/lua_med_5254_pk.bin" \
  "med_5254_mm_mmap0|mmap_pop|$S/lua_med_5254_mm.bin|0" \
  "med_5254_mm_mmap_cow32|mmap_pop|$S/lua_med_5254_mm.bin|32" \
  "med_5254_mm_read_pre|read_prepop|$S/lua_med_5254_mm.bin" \
  "comb_med_pk_mmap|combined_mmap|$L/lua33_med.list|$S/lua_med_5254_pk.bin|0" \
  "comb_med_pk_read|combined_read|$L/lua33_med.list|$S/lua_med_5254_pk.bin" \
  "comb_med_mm_cow32|combined_mmap|$L/lua33_med.list|$S/lua_med_5254_mm.bin|32" \
  "comb_max_pk_read|combined_read|$L/lua33_max.list|$S/lua_max_5254_pk.bin"

# 8. musl1336 (median, p90, max)
run_floor_group musl1336 25 \
  "statx_med_13|statx|$L/musl_med.list" \
  "statx_p90_35|statx|$L/musl_p90.list" \
  "statx_max_47|statx|$L/musl_max.list" \
  "med_5282_d_mmap0|mmap_pop|$S/musl_med_5282_d.bin|0" \
  "med_5282_d_read|read_prepop|$S/musl_med_5282_d.bin" \
  "med_5254_d_mmap0|mmap_pop|$S/musl_med_5254_d.bin|0" \
  "med_5254_d_read|read_prepop|$S/musl_med_5254_d.bin" \
  "med_5254_pk_mmap0|mmap_pop|$S/musl_med_5254_pk.bin|0" \
  "med_5254_pk_read_cold|read_cold|$S/musl_med_5254_pk.bin" \
  "med_5254_pk_read_pre|read_prepop|$S/musl_med_5254_pk.bin" \
  "med_5254_pk_read_cpy|read_prepop_memcpy|$S/musl_med_5254_pk.bin" \
  "med_5254_mm_mmap0|mmap_pop|$S/musl_med_5254_mm.bin|0" \
  "med_5254_mm_mmap_cow16|mmap_pop|$S/musl_med_5254_mm.bin|16" \
  "med_5254_mm_read_pre|read_prepop|$S/musl_med_5254_mm.bin" \
  "comb_med_d_mmap|combined_mmap|$L/musl_med.list|$S/musl_med_5254_d.bin|0" \
  "comb_med_d_read|combined_read|$L/musl_med.list|$S/musl_med_5254_d.bin" \
  "comb_med_pk_mmap|combined_mmap|$L/musl_med.list|$S/musl_med_5254_pk.bin|0" \
  "comb_med_pk_read|combined_read|$L/musl_med.list|$S/musl_med_5254_pk.bin" \
  "comb_med_mm_cow16|combined_mmap|$L/musl_med.list|$S/musl_med_5254_mm.bin|16" \
  "comb_p90_pk_read|combined_read|$L/musl_p90.list|$S/musl_p90_5254_pk.bin" \
  "comb_max_pk_read|combined_read|$L/musl_max.list|$S/musl_max_5254_pk.bin"

echo "PART 3 FLOOR SUITE COMPLETE."
