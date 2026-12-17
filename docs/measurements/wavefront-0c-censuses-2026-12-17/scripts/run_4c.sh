#!/usr/bin/env bash
set -euo pipefail

DIR="$HOME/buster-fast-bench/0c-censuses-agy"
BIN="$DIR/bin"
RES="$DIR/results/4c"
TMP="/dev/shm/wf_0c_4c_$$"
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
RAD="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/raddebugger"
HDR="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/headers"
LUA_LIST="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/lua33.list"
MUSL_LIST="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/musl1336.list"

mkdir -p "$RES" "$TMP"
trap 'rm -rf "$TMP"' EXIT

EXCL_ENV=(
  EXCLUSIVE_OWNER=agy-0c-censuses
  EXCLUSIVE_TITLE="Wavefront 0C Sub-Census 4C (#5270 complex-template 3-way census)"
  EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5270"
)

STOCK="$BIN/buster-wf-cc"
P4C="$BIN/buster-wf-census4c"

SQ_FLAGS=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
RAD_DBG_FLAGS=(-O0 -c -D_GNU_SOURCE -DBUILD_CLI=0 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"raddbg"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system")

python3 - <<'PY' > "$RES/tsc_calib.txt"
import os
for p in ["/sys/devices/system/cpu/cpu2/cpufreq/scaling_cur_freq", "/sys/devices/system/cpu/cpu2/cpufreq/cpuinfo_max_freq"]:
    if os.path.exists(p):
        print(p, open(p).read().strip())
for l in open("/proc/cpuinfo"):
    if "model name" in l or "cpu MHz" in l:
        print(l.strip())
        if "cpu MHz" in l: break
PY

# One short exclusive hold (<1s total) for single-TU Pass 1 + Pass 2 (sqlite3 + raddbg)
echo "=== 4C SINGLE-TU PASS1+PASS2 [sqlite3, raddbg] ==="
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
  set -euo pipefail
  STOCK="$1"; P4C="$2"; TMP="$3"; RES="$4"; CORP="$5"; RAD="$6"; HDR="$7"
  echo "[pre] loadavg=$(cat /proc/loadavg)"
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | awk "NR<=6"
  extract_os() {
    python3 - "$1" "$2" <<PY
import sys
in_p, out_p = sys.argv[1], sys.argv[2]
in_e, hdr, n = False, None, 0
with open(out_p, "w") as fo:
    for line in open(in_p):
        line = line.rstrip("\n")
        if line == "# COMPLEX_ENTRIES": in_e = True; continue
        if not in_e: continue
        if hdr is None: hdr = line.split("\t"); continue
        cols = line.split("\t")
        if len(cols) < 15: continue
        row = dict(zip(hdr, cols))
        if int(row["uses_total"]) == 1 and int(row["complex_compiles_top"]) >= 1:
            fo.write(row["name_h"] + " " + row["def_hash"] + "\n"); n += 1
print(f"extracted {n} top-level 1-shot complex macro keys -> {out_p}")
PY
  }
  run_one() {
    local NAME="$1"; shift
    local ok=0
    for try in 1 2; do
      rm -f "$TMP/${NAME}_s.o" "$TMP/${NAME}_p1.o" "$RES/pass1_${NAME}.tsv"
      taskset -c 2 "$STOCK" "$@" -o "$TMP/${NAME}_s.o"
      BUSTER_4C_OUT="$RES/pass1_${NAME}.tsv" taskset -c 2 "$P4C" "$@" -o "$TMP/${NAME}_p1.o"
      if cmp -s "$TMP/${NAME}_s.o" "$TMP/${NAME}_p1.o"; then ok=1; break; fi
      echo "[retry $try] $NAME pass1 differed"
    done
    [ "$ok" = 1 ] || { echo "BIT_ID PASS1 FAIL: $NAME" >&2; exit 1; }
    echo "BIT_ID PASS1 OK: $NAME ($(stat -c%s "$TMP/${NAME}_s.o") B, sha256=$(sha256sum "$TMP/${NAME}_s.o" | awk "{print \$1}"))" | tee "$RES/log_pass1_${NAME}.txt"
    extract_os "$RES/pass1_${NAME}.tsv" "$RES/oneshot_keys_${NAME}.txt"
    ok=0
    for try in 1 2; do
      rm -f "$TMP/${NAME}_s2.o" "$TMP/${NAME}_p2.o" "$RES/pass2_${NAME}.tsv"
      taskset -c 2 "$STOCK" "$@" -o "$TMP/${NAME}_s2.o"
      BUSTER_4C_FORCE_STREAM_FILE="$RES/oneshot_keys_${NAME}.txt" BUSTER_4C_OUT="$RES/pass2_${NAME}.tsv" \
        taskset -c 2 "$P4C" "$@" -o "$TMP/${NAME}_p2.o"
      if cmp -s "$TMP/${NAME}_s2.o" "$TMP/${NAME}_p2.o"; then ok=1; break; fi
      echo "[retry $try] $NAME pass2 differed"
    done
    [ "$ok" = 1 ] || { echo "BIT_ID PASS2 FAIL: $NAME" >&2; exit 1; }
    echo "BIT_ID PASS2 OK: $NAME ($(stat -c%s "$TMP/${NAME}_s2.o") B, sha256=$(sha256sum "$TMP/${NAME}_s2.o" | awk "{print \$1}"))" | tee "$RES/log_pass2_${NAME}.txt"
  }
  run_one sqlite3 -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c"
  run_one raddbg -O0 -c -D_GNU_SOURCE -DBUILD_CLI=0 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL="\"raddbg\"" -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system" "$RAD/src/raddbg/raddbg_main.c"
  echo "[post] loadavg=$(cat /proc/loadavg)"
' _ "$STOCK" "$P4C" "$TMP" "$RES" "$CORP" "$RAD" "$HDR"

# One short exclusive hold (<1s total) for Lua 33 Pass 1 + Pass 2
echo "=== 4C BATCH PASS1+PASS2 [lua33] ==="
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
  set -euo pipefail
  STOCK="$1"; P4C="$2"; TMP="$3"; RES="$4"; LIST="$5"
  mapfile -t FILES < "$LIST"
  mkdir -p "$TMP/lua_s" "$TMP/lua_p1" "$TMP/lua_s2" "$TMP/lua_p2"
  echo "[pre] loadavg=$(cat /proc/loadavg)"
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | awk "NR<=6"
  (cd "$TMP/lua_s" && taskset -c 2 "$STOCK" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${FILES[@]}")
  (cd "$TMP/lua_p1" && BUSTER_4C_OUT="$RES/pass1_lua33.tsv" taskset -c 2 "$P4C" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${FILES[@]}")
  diff -rq "$TMP/lua_s" "$TMP/lua_p1"
  echo "BIT_ID PASS1 OK: lua33 (${#FILES[@]} units)" | tee "$RES/log_pass1_lua33.txt"
  python3 - "$RES/pass1_lua33.tsv" "$RES/oneshot_keys_lua33.txt" <<PY
import sys
in_p, out_p = sys.argv[1], sys.argv[2]
in_e, hdr, n = False, None, 0
with open(out_p, "w") as fo:
    for line in open(in_p):
        line = line.rstrip("\n")
        if line == "# COMPLEX_ENTRIES": in_e = True; continue
        if not in_e: continue
        if hdr is None: hdr = line.split("\t"); continue
        cols = line.split("\t")
        if len(cols) < 15: continue
        row = dict(zip(hdr, cols))
        if int(row["uses_total"]) == 1 and int(row["complex_compiles_top"]) >= 1:
            fo.write(row["name_h"] + " " + row["def_hash"] + "\n"); n += 1
print(f"extracted {n} top-level 1-shot complex macro keys -> {out_p}")
PY
  (cd "$TMP/lua_s2" && taskset -c 2 "$STOCK" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${FILES[@]}")
  (cd "$TMP/lua_p2" && BUSTER_4C_FORCE_STREAM_FILE="$RES/oneshot_keys_lua33.txt" BUSTER_4C_OUT="$RES/pass2_lua33.tsv" \
    taskset -c 2 "$P4C" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${FILES[@]}")
  diff -rq "$TMP/lua_s2" "$TMP/lua_p2"
  echo "BIT_ID PASS2 OK: lua33 (${#FILES[@]} units)" | tee "$RES/log_pass2_lua33.txt"
  echo "[post] loadavg=$(cat /proc/loadavg)"
' _ "$STOCK" "$P4C" "$TMP" "$RES" "$LUA_LIST"

# One short exclusive hold (<2s total) for musl 1,336 Pass 1 + Pass 2
echo "=== 4C BATCH PASS1+PASS2 [musl1336] ==="
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 180 bash -c '
  set -euo pipefail
  STOCK="$1"; P4C="$2"; TMP="$3"; RES="$4"; LIST="$5"; CORP="$6"
  mapfile -t FILES < "$LIST"
  mkdir -p "$TMP/musl_s" "$TMP/musl_p1" "$TMP/musl_s2" "$TMP/musl_p2"
  FLAGS=(-w -std=c99 -D_XOPEN_SOURCE=700
    -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal"
    -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include"
    -I"$CORP/libc/musl/include")
  echo "[pre] loadavg=$(cat /proc/loadavg)"
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | awk "NR<=6"
  (cd "$TMP/musl_s" && taskset -c 2 "$STOCK" "${FLAGS[@]}" -c "${FILES[@]}")
  (cd "$TMP/musl_p1" && BUSTER_4C_OUT="$RES/pass1_musl1336.tsv" taskset -c 2 "$P4C" "${FLAGS[@]}" -c "${FILES[@]}")
  diff -rq "$TMP/musl_s" "$TMP/musl_p1"
  echo "BIT_ID PASS1 OK: musl1336 (${#FILES[@]} units)" | tee "$RES/log_pass1_musl1336.txt"
  python3 - "$RES/pass1_musl1336.tsv" "$RES/oneshot_keys_musl1336.txt" <<PY
import sys
in_p, out_p = sys.argv[1], sys.argv[2]
in_e, hdr, n = False, None, 0
with open(out_p, "w") as fo:
    for line in open(in_p):
        line = line.rstrip("\n")
        if line == "# COMPLEX_ENTRIES": in_e = True; continue
        if not in_e: continue
        if hdr is None: hdr = line.split("\t"); continue
        cols = line.split("\t")
        if len(cols) < 15: continue
        row = dict(zip(hdr, cols))
        if int(row["uses_total"]) == 1 and int(row["complex_compiles_top"]) >= 1:
            fo.write(row["name_h"] + " " + row["def_hash"] + "\n"); n += 1
print(f"extracted {n} top-level 1-shot complex macro keys -> {out_p}")
PY
  (cd "$TMP/musl_s2" && taskset -c 2 "$STOCK" "${FLAGS[@]}" -c "${FILES[@]}")
  (cd "$TMP/musl_p2" && BUSTER_4C_FORCE_STREAM_FILE="$RES/oneshot_keys_musl1336.txt" BUSTER_4C_OUT="$RES/pass2_musl1336.tsv" \
    taskset -c 2 "$P4C" "${FLAGS[@]}" -c "${FILES[@]}")
  diff -rq "$TMP/musl_s2" "$TMP/musl_p2"
  echo "BIT_ID PASS2 OK: musl1336 (${#FILES[@]} units)" | tee "$RES/log_pass2_musl1336.txt"
  echo "[post] loadavg=$(cat /proc/loadavg)"
' _ "$STOCK" "$P4C" "$TMP" "$RES" "$MUSL_LIST" "$CORP"

echo "=== 4C_ALL_DONE ==="
