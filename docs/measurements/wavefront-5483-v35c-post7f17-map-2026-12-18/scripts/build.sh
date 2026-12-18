#!/usr/bin/env bash
set -euo pipefail
WORK="$HOME/buster-fast-bench/census-5483-v35c-post7f17-map"
SRC="$WORK/src"
BIN="$WORK/bin"
RAW="$WORK/raw"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
mkdir -p "$BIN" "$RAW"

# Fix musl1336.list to match wf_gates.c basename deduplication (exactly 1,336 units)
python3 - <<'PY' > "$WORK/corpora/musl1336.list"
import os
root = "/var/lib/buster-9700x/corpora/preprocessor-391e729af658/libc/musl/src"
subdirs = sorted(d for d in os.listdir(root) if not d.startswith(".") and os.path.isdir(os.path.join(root, d)))
seen = set()
out = []
for p in (0, 1):
    for sd in subdirs:
        d = os.path.join(root, sd, "x86_64") if p == 0 else os.path.join(root, sd)
        if not os.path.isdir(d): continue
        for fn in sorted(os.listdir(d)):
            if fn.endswith(".c") and fn not in seen:
                seen.add(fn)
                out.append(os.path.join(d, fn))
for path in out:
    print(path)
PY
echo "musl1336 count: $(wc -l < "$WORK/corpora/musl1336.list")"
echo "lua33 count: $(wc -l < "$WORK/corpora/lua33.list")"

# 1. Production buster-wf-cc
"$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -static \
  -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
  -I"$SRC/src" "$SRC/tools/wavefront/wf_cc.c" -o "$BIN/buster-wf-cc"

# 2. Debug-line-table buster-wf-cc-g (-gline-tables-only, verified .text* byte-identical!)
"$CLANG" -O3 -gline-tables-only -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -static \
  -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
  -I"$SRC/src" "$SRC/tools/wavefront/wf_cc.c" -o "$BIN/buster-wf-cc-g"

# 3. Uninstrumented buster-wf (-no-pie -gline-tables-only) for --perf-stages
"$CLANG" -O3 -gline-tables-only -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -no-pie \
  -I"$SRC/src" "$SRC/tools/wavefront/wf_driver.c" -o "$BIN/buster-wf" -lm

# 4. parrun & thpoff
"$CLANG" -O2 -Wall -Wextra -Werror "$WORK/scripts/parrun.c" -o "$BIN/parrun"
"$CLANG" -O2 -Wall -Wextra -Werror "$WORK/scripts/thpoff.c" -o "$BIN/thpoff"

# Verify EVERY executable code section is byte-identical between buster-wf-cc and buster-wf-cc-g
echo "=== CODE SECTION BYTE-IDENTITY CHECK (buster-wf-cc vs buster-wf-cc-g) ===" | tee "$RAW/code_identity.txt"
python3 - <<'PY' | tee -a "$RAW/code_identity.txt"
import hashlib, subprocess, sys, tempfile, os
work = os.path.expanduser("~/buster-fast-bench/census-5483-v35c-post7f17-map")
a = f"{work}/bin/buster-wf-cc"
b = f"{work}/bin/buster-wf-cc-g"
def get_exec_secs(path):
    out = subprocess.check_output(["readelf", "-SW", path], text=True)
    secs = []
    for line in out.splitlines():
        if "PROGBITS" in line and "AX" in line:
            parts = line.split()
            for tok in parts:
                if tok.startswith("."):
                    secs.append(tok)
                    break
    return secs
sa = get_exec_secs(a)
sb = get_exec_secs(b)
assert sa == sb, f"Section list mismatch: {sa} vs {sb}"
ok = True
with tempfile.TemporaryDirectory() as td:
    for sec in sa:
        fa = os.path.join(td, "a.bin")
        fb = os.path.join(td, "b.bin")
        subprocess.check_call(["objcopy", "-O", "binary", "-j", sec, a, fa])
        subprocess.check_call(["objcopy", "-O", "binary", "-j", sec, b, fb])
        ba = open(fa, "rb").read()
        bb = open(fb, "rb").read()
        ha = hashlib.sha256(ba).hexdigest()
        hb = hashlib.sha256(bb).hexdigest()
        eq = (ba == bb)
        print(f"{sec:22s} size={len(ba):7d} B  sha256_cc={ha[:16]}  sha256_cc_g={hb[:16]}  IDENTICAL={eq}")
        if not eq:
            ok = False
if not ok:
    sys.exit(1)
print("ALL EXECUTABLE SECTIONS 100% BYTE-IDENTICAL!")
PY

nm -nS "$BIN/buster-wf-cc-g" > "$RAW/nm_wf_cc_g.txt"
readelf -SW "$BIN/buster-wf-cc-g" > "$RAW/sections_wf_cc_g.txt"
readelf -SW "$BIN/buster-wf" > "$RAW/sections_wf.txt"
nm -nS "$BIN/buster-wf" > "$RAW/nm_wf.txt"
echo "BUILD COMPLETE"
