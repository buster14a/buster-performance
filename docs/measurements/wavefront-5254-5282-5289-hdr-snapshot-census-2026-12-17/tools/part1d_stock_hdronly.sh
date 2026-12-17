#!/usr/bin/env bash
set -euo pipefail

DIR="$HOME/buster-fast-bench/census-5254-5282-5289"
STOCK="$DIR/bin/buster-wf-cc"
WB="$DIR/bin/wf_bench"
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
RAD="$DIR/corpora/rad/raddebugger"
HDR="$DIR/corpora/rad/headers"
LUA_LIST="$DIR/corpora/lua33.list"
MUSL_LIST="$DIR/corpora/musl1336.list"
RES="$DIR/results"
TMP="/dev/shm/wf_5254_1d_$$"

mkdir -p "$RES" "$TMP/src" "$TMP/lua_src" "$TMP/musl_src" "$TMP/o"
trap 'rm -rf "$TMP"' EXIT

EXCL_ENV=(
  EXCLUSIVE_OWNER=agy-5254-census
  EXCLUSIVE_TITLE="Wavefront #5254/#5282/#5289 Part 1D zero-overhead stock hdr-only (CPU 2)"
  EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5254"
)

RAD_COMMON=(-O0 -c -w -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1
  -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -nostdinc
  -I"$RAD/src" -I"$RAD/local" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16"
  -isystem "$HDR/gui" -isystem "$HDR/clang" -isystem "$HDR/system")

# Extract exact contiguous header preambles (identical flags & include search dirs, zero .c body!)
python3 - "$RAD" "$CORP" "$LUA_LIST" "$MUSL_LIST" "$TMP" << "PY"
import os, sys, re

rad, corp, lua_list, musl_list, tmp = sys.argv[1:6]

def extract_rad_hdr_preamble(src_path, dst_path):
    """Stop right before the first #include \"...c\" line (keeps all #define and .h #includes verbatim)."""
    out = []
    with open(src_path, "r", encoding="utf-8", errors="replace") as f:
        for line in f:
            s = line.lstrip()
            if s.startswith("#include") and ('.c"' in s or ".c>" in s):
                break
            out.append(line)
    out.append("\n#if 0\n#include \"u1.c\"\n#include \"u2.c\"\n#include \"u3.c\"\n#endif\nint _wf_census_hdr_sentinel;\n")
    with open(dst_path, "w", encoding="utf-8") as f:
        f.writelines(out)
    return len(out)

def extract_c_preamble(src_path, dst_path):
    """Extract leading preprocessor/comment preamble up to first non-PP C line (matching wf preamble boundary),
    closing any still-open #if blocks safely only if needed (or stopping at top-level depth 0)."""
    lines = open(src_path, "r", encoding="utf-8", errors="replace").readlines()
    depth = 0
    in_blk = False
    last_good = 0
    saw_inc = False
    i = 0
    while i < len(lines):
        line = lines[i]
        # Join backslash-continued lines
        full = line
        while full.rstrip("\r\n").endswith("\\") and i + 1 < len(lines):
            i += 1
            full += lines[i]
        s = full.strip()
        # Simple comment tracking
        tmp_s = s
        if in_blk:
            if "*/" in tmp_s:
                in_blk = False
                tmp_s = tmp_s.split("*/", 1)[1].strip()
            else:
                i += 1
                continue
        while "/*" in tmp_s:
            pre, rest = tmp_s.split("/*", 1)
            if "*/" in rest:
                tmp_s = (pre + " " + rest.split("*/", 1)[1]).strip()
            else:
                in_blk = True
                tmp_s = pre.strip()
                break
        if "//" in tmp_s:
            tmp_s = tmp_s.split("//", 1)[0].strip()
        if not tmp_s:
            if depth == 0:
                last_good = i + 1
            i += 1
            continue
        if tmp_s.startswith("#"):
            m = re.match(r"^#\s*([a-zA-Z_]+)", tmp_s)
            kw = m.group(1) if m else ""
            if kw in ("if", "ifdef", "ifndef"):
                depth += 1
            elif kw == "endif":
                depth = max(0, depth - 1)
            elif kw == "include":
                saw_inc = True
            if depth == 0:
                last_good = i + 1
            i += 1
            continue
        # First non-preprocessor C token at depth 0 stops preamble
        if depth == 0:
            break
        i += 1
    out = lines[:last_good]
    out.append("\nint _wf_census_hdr_sentinel;\n")
    with open(dst_path, "w", encoding="utf-8") as f:
        f.writelines(out)
    return saw_inc, last_good

# RAD targets (exact contiguous .h preamble before first .c include)
print("raddbg_hdr lines:", extract_rad_hdr_preamble(f"{rad}/src/raddbg/raddbg_main.c", f"{tmp}/src/raddbg_hdr.c"))
print("radbin_hdr lines:", extract_rad_hdr_preamble(f"{rad}/src/radbin/radbin_main.c", f"{tmp}/src/radbin_hdr.c"))
print("lnk_hdr    lines:", extract_rad_hdr_preamble(f"{rad}/src/linker/lnk.c", f"{tmp}/src/lnk_hdr.c"))

# shell.c: keep lines 1..205 (everything up to before first function body — includes L61-62 typedefs + L152..200 #includes)
# Actually let's find exact first function or last top-preamble #include in shell.c!
with open(f"{corp}/sqlite/shell.c", "r", encoding="utf-8", errors="replace") as f:
    sh_lines = f.readlines()
# Find line right before first function definition after initial includes (around line 550? Let's stop right after sqlite3.h include!)
sh_cut = 0
for idx, l in enumerate(sh_lines):
    if '#include "sqlite3.h"' in l or '#include <sqlite3.h>' in l:
        sh_cut = idx + 1
        break
# Include any contiguous #includes immediately after sqlite3.h
while sh_cut < len(sh_lines) and (sh_lines[sh_cut].strip() == "" or sh_lines[sh_cut].lstrip().startswith(("#", "/*", "*", "//"))):
    sh_cut += 1
# Ensure #if depth is 0 by checking
d = 0
best_sh = 0
for idx in range(min(sh_cut + 200, len(sh_lines))):
    s = sh_lines[idx].lstrip()
    if s.startswith("#if"): d += 1
    elif s.startswith("#endif"): d = max(0, d - 1)
    if d == 0 and idx >= sh_cut - 1:
        best_sh = idx + 1
        break
with open(f"{tmp}/src/shell_hdr.c", "w") as f:
    f.writelines(sh_lines[:best_sh])
    f.write("\nint _wf_census_hdr_sentinel;\n")
print("shell_hdr  lines:", best_sh)

# Lua 33 preambles
lua_hdrs = []
for p in open(lua_list):
    p = p.strip()
    if not p: continue
    b = os.path.basename(p)
    dst = os.path.join(tmp, "lua_src", b)
    extract_c_preamble(p, dst)
    lua_hdrs.append((os.path.dirname(p), dst, b[:-2]))
with open(f"{tmp}/lua33_hdr.list", "w") as f:
    for d, dst, stem in lua_hdrs:
        f.write(f"{d}\t{dst}\t{stem}\n")
print("lua33_hdr  units:", len(lua_hdrs))

# musl 1,336 preambles
musl_hdrs = []
for p in open(musl_list):
    p = p.strip()
    if not p: continue
    b = os.path.basename(p)
    dst = os.path.join(tmp, "musl_src", b)
    extract_c_preamble(p, dst)
    musl_hdrs.append((os.path.dirname(p), dst, b[:-2]))
with open(f"{tmp}/musl1336_hdr.list", "w") as f:
    for d, dst, stem in musl_hdrs:
        f.write(f"{d}\t{dst}\t{stem}\n")
print("musl1336_hdr units:", len(musl_hdrs))
PY

# Build wf_bench --perproc-list files (include original source dir with -I so relative #include "..." resolves identically!)
: > "$TMP/lua33_hdr_perproc.list"
while IFS=$'\t' read -r sdir dst stem; do
  echo "$STOCK -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -I$sdir -c $dst -o $TMP/o/lua_${stem}.o" >> "$TMP/lua33_hdr_perproc.list"
done < "$TMP/lua33_hdr.list"

: > "$TMP/musl1336_hdr_perproc.list"
while IFS=$'\t' read -r sdir dst stem; do
  echo "$STOCK -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$sdir -I$CORP/libc/musl/arch/x86_64 -I$CORP/libc/musl/arch/generic -I$CORP/musl-generated/obj/src/internal -I$CORP/libc/musl/src/include -I$CORP/libc/musl/src/internal -I$CORP/musl-generated/obj/include -I$CORP/libc/musl/include -c $dst -o $TMP/o/musl_${stem}.o" >> "$TMP/musl1336_hdr_perproc.list"
done < "$TMP/musl1336_hdr.list"

OUT="$RES/stock_hdronly_wfbench.txt"
rm -f "$OUT"

run_hdr_cold() {
  local name="$1"; local reps="$2"; shift 2
  echo "=== STOCK HDR-ONLY COLD [$name] ===" | tee -a "$OUT"
  env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
    set -euo pipefail
    WB="$1"; WDIR="$2"; REPS="$3"; shift 3
    echo "[pre] loadavg=$(cat /proc/loadavg)"
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
    "$WB" --cpu 2 --reps "$REPS" --perf-reps 5 -C "$WDIR" -- "$@"
    echo "[post] loadavg=$(cat /proc/loadavg)"
  ' _ "$WB" "$TMP/o" "$reps" "$@" 2>&1 | tee -a "$OUT"
}

run_hdr_perproc() {
  local name="$1"; local reps="$2"; local listf="$3"
  echo "=== STOCK HDR-ONLY PERPROC [$name] ===" | tee -a "$OUT"
  env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 180 bash -c '
    set -euo pipefail
    WB="$1"; REPS="$2"; LISTF="$3"
    echo "[pre] loadavg=$(cat /proc/loadavg)"
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
    "$WB" --cpu 2 --reps "$REPS" --perf-reps 5 --perproc-list "$LISTF"
    echo "[post] loadavg=$(cat /proc/loadavg)"
  ' _ "$WB" "$reps" "$listf" 2>&1 | tee -a "$OUT"
}

run_hdr_cold shell_hdr 15 "$STOCK" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite" "$TMP/src/shell_hdr.c" -o "$TMP/o/shell_hdr.o"
run_hdr_cold raddbg_hdr 11 "$STOCK" "${RAD_COMMON[@]}" -DBUILD_CLI=0 -DBUILD_TITLE_STRING_LITERAL='"raddbg"' "$TMP/src/raddbg_hdr.c" -o "$TMP/o/raddbg_hdr.o"
run_hdr_cold radbin_hdr 15 "$STOCK" "${RAD_COMMON[@]}" -DBUILD_CLI=1 -DBUILD_TITLE_STRING_LITERAL='"radbin"' "$TMP/src/radbin_hdr.c" -o "$TMP/o/radbin_hdr.o"
run_hdr_cold lnk_hdr 15 "$STOCK" "${RAD_COMMON[@]}" -DBUILD_CLI=1 -DBUILD_TITLE_STRING_LITERAL='"radlink"' -I"$RAD/src/linker" "$TMP/src/lnk_hdr.c" -o "$TMP/o/lnk_hdr.o"
run_hdr_perproc lua33_hdr_perproc 7 "$TMP/lua33_hdr_perproc.list"
run_hdr_perproc musl1336_hdr_perproc 5 "$TMP/musl1336_hdr_perproc.list"

echo "PART 1D COMPLETE."
