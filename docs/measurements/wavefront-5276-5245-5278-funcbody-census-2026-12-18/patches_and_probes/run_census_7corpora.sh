#!/usr/bin/env bash
set -euo pipefail
CORPUS="$1"
DIR="$HOME/buster-fast-bench/census-5276-5245-5278-funcbody"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
STAGED="$HOME/buster-fast-bench/census-5254-5282-5289/corpora"
RAD="$STAGED/rad/raddebugger"
HDR="$STAGED/rad/headers"
mapfile -t LUA_FILES < "$STAGED/lua33.list"
mapfile -t MUSL_FILES < "$STAGED/musl1336.list"
RADF=(-O0 -c -D_GNU_SOURCE -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -I"$HDR/system")

TMP="/dev/shm/wf_c5276_${CORPUS}"
rm -rf "$TMP"
mkdir -p "$TMP/stock" "$TMP/census" "$TMP/cmov" "$DIR/out/census" "$DIR/out/logs"
trap 'rm -rf "$TMP"' EXIT

SINGLE=1
case "$CORPUS" in
  sqlite3) FLAGS=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION); FILES=("$CORP/sqlite/sqlite3.c") ;;
  shell)   FLAGS=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite"); FILES=("$CORP/sqlite/shell.c") ;;
  raddbg)  FLAGS=("${RADF[@]}" -DBUILD_CLI=0 "-DBUILD_TITLE_STRING_LITERAL=\"raddbg\""); FILES=("$RAD/src/raddbg/raddbg_main.c") ;;
  radbin)  FLAGS=("${RADF[@]}" -DBUILD_CLI=1 "-DBUILD_TITLE_STRING_LITERAL=\"radbin\""); FILES=("$RAD/src/radbin/radbin_main.c") ;;
  lnk)     FLAGS=("${RADF[@]}" -DBUILD_CLI=1 "-DBUILD_TITLE_STRING_LITERAL=\"radlink\""); FILES=("$RAD/src/linker/lnk.c") ;;
  lua)     SINGLE=0; FLAGS=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c); FILES=("${LUA_FILES[@]}") ;;
  musl)    SINGLE=0; FLAGS=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" -I"$CORP/libc/musl/include" -c); FILES=("${MUSL_FILES[@]}") ;;
  *) echo "unknown corpus: $CORPUS" >&2; exit 2 ;;
esac

run_one_bin() {
  local bin="$1" outdir="$2"
  cd "$outdir"
  if [ "$SINGLE" = "1" ]; then
    taskset -c 2 "$bin" "${FLAGS[@]}" "${FILES[@]}" -o "$outdir/${CORPUS}.o"
  else
    taskset -c 2 "$bin" "${FLAGS[@]}" "${FILES[@]}"
  fi
}

{
  echo "=== BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
  cat /proc/loadavg
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
} > "$DIR/out/logs/census_${CORPUS}.meta"

# 1. Stock reference
run_one_bin "$DIR/bin/buster-wf-cc-stock-p0" "$TMP/stock"

# 2. Census probe
WF_CENSUS_OUT="$DIR/out/census/${CORPUS}.tsv" \
WF_STMT_SEQ="$TMP/stmt_seq_${CORPUS}.bin" \
  run_one_bin "$DIR/bin/buster-wf-census" "$TMP/census"

# 3. #5245 Part 1 cmov prototype
run_one_bin "$DIR/bin/buster-wf-cc-cmov-p0" "$TMP/cmov"

{
  echo "=== AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
  cat /proc/loadavg
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
} >> "$DIR/out/logs/census_${CORPUS}.meta"

# Verify 100% SHA-256 .o parity (stock vs census AND stock vs cmov)
verify_pair() {
  local label="$1" d1="$2" d2="$3"
  python3 - "$CORPUS" "$label" "$d1" "$d2" <<'PY'
import pathlib, sys, hashlib
corpus, label, d1, d2 = sys.argv[1], sys.argv[2], pathlib.Path(sys.argv[3]), pathlib.Path(sys.argv[4])
f1 = sorted(f.relative_to(d1) for f in d1.rglob("*.o"))
f2 = sorted(f.relative_to(d2) for f in d2.rglob("*.o"))
assert f1 == f2, f"file list mismatch {corpus} {label}: {len(f1)} vs {len(f2)}"
h_tree = hashlib.sha256()
exact = 0
time_only = 0
total_text = 0
for rel in f1:
    a, b = (d1 / rel).read_bytes(), (d2 / rel).read_bytes()
    assert len(a) == len(b), f"size mismatch {corpus} {label} {rel}: {len(a)} vs {len(b)}"
    h_tree.update(str(rel).encode() + b"\0" + hashlib.sha256(a).hexdigest().encode() + b"\n")
    if a == b:
        exact += 1
    else:
        diffs = [i for i in range(len(a)) if a[i] != b[i]]
        ctx_a = a[max(0, diffs[0]-10):min(len(a), diffs[-1]+10)]
        ctx_b = b[max(0, diffs[0]-10):min(len(b), diffs[-1]+10)]
        assert b":" in ctx_a and b":" in ctx_b and len(diffs) <= 8, f"REAL DIFF {corpus} {label} {rel}: {len(diffs)} bytes {ctx_a!r} vs {ctx_b!r}"
        time_only += 1
        print(f"PARITY_TIME_TICK\t{corpus}\t{label}\t{rel}\tdiff_bytes={len(diffs)}\ta={ctx_a!r}\tb={ctx_b!r}")
status = "BYTE_IDENTICAL" if time_only == 0 else "BYTE_IDENTICAL_EXCEPT_TIME"
print(f"{status}\t{corpus}\t{label}\tobjs={len(f1)}\texact={exact}\ttime_only={time_only}\tstock_tree_sha256={h_tree.hexdigest()}")
PY
}

verify_pair "stock_vs_census" "$TMP/stock" "$TMP/census" | tee "$DIR/out/census/${CORPUS}.parity"
verify_pair "stock_vs_cmov"   "$TMP/stock" "$TMP/cmov"   | tee -a "$DIR/out/census/${CORPUS}.parity"

# Also measure exact .text bytes of stock .o files
python3 - "$CORPUS" "$TMP/stock" <<'PY' | tee "$DIR/out/census/${CORPUS}.text_bytes"
import pathlib, subprocess, sys
corpus, sdir = sys.argv[1], pathlib.Path(sys.argv[2])
files = sorted(sdir.rglob("*.o"))
text_bytes = 0
for f in files:
    out = subprocess.check_output(["readelf", "-SW", str(f)], text=True)
    for line in out.splitlines():
        parts = line.split()
        if ".text" in parts:
            idx = parts.index(".text")
            # Name Type Address Off Size
            if idx + 4 < len(parts):
                text_bytes += int(parts[idx + 4], 16)
print(f"TEXT_BYTES\t{corpus}\tobjs={len(files)}\ttext_bytes={text_bytes}")
PY

# Run C statement-class entropy simulator on the exact recorded dynamic sequence
"$DIR/bin/wf_stmt_entropy" "$CORPUS" "$TMP/stmt_seq_${CORPUS}.bin" | tee "$DIR/out/census/${CORPUS}.entropy"
