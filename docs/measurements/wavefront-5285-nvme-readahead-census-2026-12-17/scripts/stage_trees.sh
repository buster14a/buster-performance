#!/usr/bin/env bash
set -euo pipefail

BASE="$HOME/buster-fast-bench/census-5285-nvme"
LOCK="$BASE/scripts/run_locked.sh"
WFCC="$BASE/bin/buster-wf-cc"
EVICT="$BASE/bin/evict_verify"
GATE="$BASE/bin/warm_gate_bench"
ORIG_RAD="$HOME/buster-fast-bench/census-5284/corpora_local/rad"
ORIG_MUSL="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
SHM="/dev/shm/census-5285"

rm -rf "$BASE/trees" "$BASE/deps" "$SHM"
mkdir -p "$BASE/trees" "$BASE/deps" "$SHM/ref_orig/raddbg" "$SHM/ref_orig/musl" "$SHM/ref_priv/raddbg" "$SHM/ref_priv/musl" "$SHM/out_raddbg" "$SHM/out_musl"

# 1. Generate exact musl 1,336 file list matching wf_gates.c:wf_collect_musl_files
python3 - "$ORIG_MUSL" "$BASE/deps/musl_orig_1336.list" <<'PY'
import os, sys
corpus, out_path = sys.argv[1], sys.argv[2]
src_dir = os.path.join(corpus, "libc", "musl", "src")
subdirs = sorted(d for d in os.listdir(src_dir) if not d.startswith(".") and os.path.isdir(os.path.join(src_dir, d)))
seen = set()
files = []
for p in (0, 1):
    for sd in subdirs:
        d = os.path.join(src_dir, sd, "x86_64") if p == 0 else os.path.join(src_dir, sd)
        if not os.path.isdir(d):
            continue
        local = sorted(f for f in os.listdir(d) if f.endswith(".c"))
        for f in local:
            if f not in seen:
                seen.add(f)
                files.append(os.path.join(d, f))
with open(out_path, "w") as fp:
    for f in files:
        fp.write(f + "\n")
print(f"Collected {len(files)} musl .c units")
assert len(files) == 1336, f"Expected 1336, got {len(files)}"
PY

# 2. Compile original raddbg_main.c with -MD -MF to get exact depfile & reference .o
RAD_FLAGS=(
  -c -w -O0 -g -mcx16
  -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES
  -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1
  '-DBUILD_GIT_HASH="5b0d5f6"'
  -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103
  -nostdinc
)

"$LOCK" "stage_raddbg_orig_md" timeout -k 5 60 "$WFCC" \
  "${RAD_FLAGS[@]}" \
  -I"$ORIG_RAD/raddebugger/src" -I"$ORIG_RAD/raddebugger/local" \
  -I"$ORIG_RAD/headers/gui/freetype2" -I"$ORIG_RAD/headers/gui/libpng16" \
  -isystem "$ORIG_RAD/headers/gui" -isystem "$ORIG_RAD/headers/clang" -isystem "$ORIG_RAD/headers/system" \
  -MD -MF "$BASE/deps/raddbg_orig.d" \
  "$ORIG_RAD/raddebugger/src/raddbg/raddbg_main.c" \
  -o "$SHM/ref_orig/raddbg/raddbg.o"

# Also compile original musl 1,336 with -MD to get exact 1,336 depfiles & reference .o
mapfile -t MUSL_ORIG_FILES < "$BASE/deps/musl_orig_1336.list"
"$LOCK" "stage_musl_orig_md" bash -c '
  cd "$1"; shift
  exec timeout -k 5 60 "$@"
' _ "$SHM/ref_orig/musl" "$WFCC" \
  -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
  -I"$ORIG_MUSL/libc/musl/arch/x86_64" \
  -I"$ORIG_MUSL/libc/musl/arch/generic" \
  -I"$ORIG_MUSL/musl-generated/obj/src/internal" \
  -I"$ORIG_MUSL/libc/musl/src/include" \
  -I"$ORIG_MUSL/libc/musl/src/internal" \
  -I"$ORIG_MUSL/musl-generated/obj/include" \
  -I"$ORIG_MUSL/libc/musl/include" \
  -MD -c "${MUSL_ORIG_FILES[@]}"

# 3. Parse depfiles and copy ONLY exact input files using cp --reflink=never -L into private NVMe trees
python3 - "$ORIG_RAD" "$ORIG_MUSL" "$BASE" "$SHM" <<'PY'
import os, shutil, subprocess, sys

orig_rad, orig_musl, base, shm = sys.argv[1:5]
orig_clang_real = os.path.realpath(os.path.join(orig_rad, "headers", "clang"))
orig_gui_real = os.path.realpath(os.path.join(orig_rad, "headers", "gui"))

def parse_d_file(path):
    with open(path, "r") as fp:
        raw = fp.read()
    # Join backslash-newline continuations
    raw = raw.replace("\\\r\n", " ").replace("\\\n", " ")
    deps = []
    for line in raw.splitlines():
        if ":" not in line:
            continue
        rhs = line.split(":", 1)[1]
        i = 0
        n = len(rhs)
        while i < n:
            while i < n and rhs[i] in " \t":
                i += 1
            if i >= n:
                break
            tok = []
            while i < n and rhs[i] not in " \t":
                if rhs[i] == "\\" and i + 1 < n and rhs[i + 1] in " #\\":
                    tok.append(rhs[i + 1])
                    i += 2
                elif rhs[i] == "$" and i + 1 < n and rhs[i + 1] == "$":
                    tok.append("$")
                    i += 2
                else:
                    tok.append(rhs[i])
                    i += 1
            if tok:
                deps.append("".join(tok))
    return deps

def copy_noreflink(src, dst):
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    if not os.path.exists(dst):
        subprocess.run(["cp", "--reflink=never", "-L", src, dst], check=True)

# --- Stage raddbg ---
rad_deps_raw = parse_d_file(os.path.join(base, "deps", "raddbg_orig.d"))
rad_tree = os.path.join(base, "trees", "raddbg")
os.makedirs(os.path.join(rad_tree, "raddebugger", "local"), exist_ok=True)
os.makedirs(os.path.join(rad_tree, "raddebugger", "build"), exist_ok=True)
os.makedirs(os.path.join(rad_tree, "headers", "gui", "freetype2"), exist_ok=True)
os.makedirs(os.path.join(rad_tree, "headers", "gui", "libpng16"), exist_ok=True)
os.makedirs(os.path.join(rad_tree, "headers", "clang"), exist_ok=True)
sys_link = os.path.join(rad_tree, "headers", "system")
if not os.path.lexists(sys_link):
    os.symlink("gui", sys_link)

rad_seen = set()
rad_copied = []
rad_rad_prefix = os.path.normpath(os.path.join(orig_rad, "raddebugger")) + "/"
rad_clang_prefix = os.path.normpath(os.path.join(orig_rad, "headers", "clang")) + "/"
rad_gui_prefix = os.path.normpath(os.path.join(orig_rad, "headers", "gui")) + "/"
rad_sys_prefix = os.path.normpath(os.path.join(orig_rad, "headers", "system")) + "/"

for p in rad_deps_raw:
    pn = os.path.normpath(p)
    if pn.startswith(rad_rad_prefix):
        rel = pn[len(rad_rad_prefix):]
        dst = os.path.join(rad_tree, "raddebugger", rel)
    elif pn.startswith(rad_clang_prefix):
        rel = pn[len(rad_clang_prefix):]
        dst = os.path.join(rad_tree, "headers", "clang", rel)
    elif pn.startswith(rad_gui_prefix):
        rel = pn[len(rad_gui_prefix):]
        dst = os.path.join(rad_tree, "headers", "gui", rel)
    elif pn.startswith(rad_sys_prefix):
        rel = pn[len(rad_sys_prefix):]
        dst = os.path.join(rad_tree, "headers", "gui", rel)
    elif pn.startswith(orig_clang_real + "/"):
        rel = pn[len(orig_clang_real) + 1:]
        dst = os.path.join(rad_tree, "headers", "clang", rel)
    elif pn.startswith(orig_gui_real + "/"):
        rel = pn[len(orig_gui_real) + 1:]
        dst = os.path.join(rad_tree, "headers", "gui", rel)
    else:
        raise RuntimeError(f"Unexpected raddbg dep path: {p} (norm: {pn})")
    dst_norm = os.path.normpath(dst)
    if dst_norm not in rad_seen:
        rad_seen.add(dst_norm)
        copy_noreflink(p, dst_norm)
        rad_copied.append(dst_norm)

rad_bytes = sum(os.path.getsize(f) for f in rad_copied)
print(f"Staged raddbg private NVMe tree: {len(rad_copied)} files, {rad_bytes} bytes ({rad_bytes/1e6:.2f} MB)")

# --- Stage musl ---
musl_tree = os.path.join(base, "trees", "musl")
for inc in [
    "libc/musl/arch/x86_64",
    "libc/musl/arch/generic",
    "musl-generated/obj/src/internal",
    "libc/musl/src/include",
    "libc/musl/src/internal",
    "musl-generated/obj/include",
    "libc/musl/include",
]:
    os.makedirs(os.path.join(musl_tree, inc), exist_ok=True)

with open(os.path.join(base, "deps", "musl_orig_1336.list")) as fp:
    musl_c_list = [l.strip() for l in fp if l.strip()]

musl_prefix = os.path.normpath(orig_musl) + "/"
musl_seen = set()
musl_copied = []
musl_priv_c = []

for cfile in musl_c_list:
    cn = os.path.normpath(cfile)
    assert cn.startswith(musl_prefix), f"Unexpected musl .c path: {cn}"
    rel = cn[len(musl_prefix):]
    priv_c = os.path.join(musl_tree, rel)
    musl_priv_c.append(priv_c)
    stem = os.path.splitext(os.path.basename(cfile))[0]
    dpath = os.path.join(shm, "ref_orig", "musl", stem + ".d")
    deps = parse_d_file(dpath)
    for p in deps:
        pn = os.path.normpath(p)
        if not pn.startswith(musl_prefix):
            raise RuntimeError(f"Unexpected musl dep path: {p} (norm: {pn})")
        prel = pn[len(musl_prefix):]
        dst = os.path.normpath(os.path.join(musl_tree, prel))
        if dst not in musl_seen:
            musl_seen.add(dst)
            copy_noreflink(p, dst)
            musl_copied.append(dst)

with open(os.path.join(base, "deps", "musl_priv_1336.list"), "w") as fp:
    for f in musl_priv_c:
        fp.write(f + "\n")

musl_bytes = sum(os.path.getsize(f) for f in musl_copied)
print(f"Staged musl private NVMe tree: {len(musl_copied)} files, {musl_bytes} bytes ({musl_bytes/1e6:.2f} MB)")
PY

# Flush all newly copied private NVMe files to disk so pages are clean!
sync

# 4. Generate authentic #5301 depfiles on the PRIVATE NVMe trees + check SHA-256 & strace containment!
PRIV_RAD="$BASE/trees/raddbg"
PRIV_MUSL="$BASE/trees/musl"

# Compile private raddbg with -MD -MF (using absolute paths inside trees/raddbg)
"$LOCK" "stage_raddbg_priv_md" timeout -k 5 60 "$WFCC" \
  "${RAD_FLAGS[@]}" \
  -I"$PRIV_RAD/raddebugger/src" -I"$PRIV_RAD/raddebugger/local" \
  -I"$PRIV_RAD/headers/gui/freetype2" -I"$PRIV_RAD/headers/gui/libpng16" \
  -isystem "$PRIV_RAD/headers/gui" -isystem "$PRIV_RAD/headers/clang" -isystem "$PRIV_RAD/headers/system" \
  -MD -MF "$BASE/deps/raddbg.d" \
  "$PRIV_RAD/raddebugger/src/raddbg/raddbg_main.c" \
  -o "$SHM/ref_priv/raddbg/raddbg.o"

# Also compile private raddbg from raddebugger/build with relative paths to verify byte-identity vs original relative build!
"$LOCK" "stage_raddbg_rel_check" bash -c '
  ORIG_RAD="$1"; PRIV_RAD="$2"; WFCC="$3"; SHM="$4"
  shift 4
  mkdir -p "$SHM/rel_chk"
  (cd "$ORIG_RAD/raddebugger/src" && "$WFCC" "$@" -I. -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system raddbg/raddbg_main.c -o "$SHM/rel_chk/orig_rel.o")
  (cd "$PRIV_RAD/raddebugger/src" && "$WFCC" "$@" -I. -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system raddbg/raddbg_main.c -o "$SHM/rel_chk/priv_rel.o")
  sha256sum "$SHM/rel_chk/orig_rel.o" "$SHM/rel_chk/priv_rel.o" "$SHM/ref_orig/raddbg/raddbg.o" "$SHM/ref_priv/raddbg/raddbg.o"
' _ "$ORIG_RAD" "$PRIV_RAD" "$WFCC" "$SHM" "${RAD_FLAGS[@]}"

# Compile private musl 1,336 with -MD
mapfile -t MUSL_PRIV_FILES < "$BASE/deps/musl_priv_1336.list"
"$LOCK" "stage_musl_priv_md" bash -c '
  cd "$1"; shift
  exec timeout -k 5 60 "$@"
' _ "$SHM/ref_priv/musl" "$WFCC" \
  -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
  -I"$PRIV_MUSL/libc/musl/arch/x86_64" \
  -I"$PRIV_MUSL/libc/musl/arch/generic" \
  -I"$PRIV_MUSL/musl-generated/obj/src/internal" \
  -I"$PRIV_MUSL/libc/musl/src/include" \
  -I"$PRIV_MUSL/libc/musl/src/internal" \
  -I"$PRIV_MUSL/musl-generated/obj/include" \
  -I"$PRIV_MUSL/libc/musl/include" \
  -MD -c "${MUSL_PRIV_FILES[@]}"

# Build deduplicated #5301-format musl.d and canonical eviction file lists from the private #5301 depfiles!
python3 - "$BASE" "$SHM" <<'PY'
import hashlib, os, sys
base, shm = sys.argv[1:3]

def parse_d_file(path):
    with open(path, "r") as fp:
        raw = fp.read()
    raw = raw.replace("\\\r\n", " ").replace("\\\n", " ")
    deps = []
    for line in raw.splitlines():
        if ":" not in line:
            continue
        rhs = line.split(":", 1)[1]
        i = 0
        n = len(rhs)
        while i < n:
            while i < n and rhs[i] in " \t":
                i += 1
            if i >= n:
                break
            tok = []
            while i < n and rhs[i] not in " \t":
                if rhs[i] == "\\" and i + 1 < n and rhs[i + 1] in " #\\":
                    tok.append(rhs[i + 1])
                    i += 2
                elif rhs[i] == "$" and i + 1 < n and rhs[i + 1] == "$":
                    tok.append("$")
                    i += 2
                else:
                    tok.append(rhs[i])
                    i += 1
            if tok:
                deps.append("".join(tok))
    return deps

# raddbg private file list (realpath deduplicated so symlink headers/system -> gui deduplicates to same inode)
rad_deps = parse_d_file(os.path.join(base, "deps", "raddbg.d"))
rad_real = []
seen = set()
for p in rad_deps:
    rp = os.path.realpath(p)
    assert rp.startswith(os.path.realpath(os.path.join(base, "trees", "raddbg")) + "/"), f"ESCAPED TREE: {p} -> {rp}"
    if rp not in seen:
        seen.add(rp)
        rad_real.append(rp)
with open(os.path.join(base, "trees", "raddbg_files.list"), "w") as fp:
    for p in rad_real:
        fp.write(p + "\n")
with open(os.path.join(base, "trees", "raddbg_files_plus_dep.list"), "w") as fp:
    for p in rad_real:
        fp.write(p + "\n")
    fp.write(os.path.realpath(os.path.join(base, "deps", "raddbg.d")) + "\n")
print(f"raddbg private depfile: {len(rad_deps)} entries -> {len(rad_real)} unique regular files, {sum(os.path.getsize(x) for x in rad_real)} bytes")

# musl private depfile union in exact batch inclusion order
with open(os.path.join(base, "deps", "musl_priv_1336.list")) as fp:
    musl_c = [l.strip() for l in fp if l.strip()]

musl_real = []
mseen = set()
musl_all_d_lines = []
for c in musl_c:
    stem = os.path.splitext(os.path.basename(c))[0]
    dp = os.path.join(shm, "ref_priv", "musl", stem + ".d")
    with open(dp) as fp:
        musl_all_d_lines.append(fp.read())
    for p in parse_d_file(dp):
        rp = os.path.realpath(p)
        assert rp.startswith(os.path.realpath(os.path.join(base, "trees", "musl")) + "/"), f"ESCAPED TREE: {p} -> {rp}"
        if rp not in mseen:
            mseen.add(rp)
            musl_real.append(rp)

with open(os.path.join(base, "deps", "musl_concat.d"), "w") as fp:
    fp.write("".join(musl_all_d_lines))
# Single-rule Make .d format (deduplicated, inclusion order) matching #5301 syntax
with open(os.path.join(base, "deps", "musl.d"), "w") as fp:
    fp.write("musl_batch.o: " + " \\\n  ".join(musl_real) + "\n")

with open(os.path.join(base, "trees", "musl_files.list"), "w") as fp:
    for p in musl_real:
        fp.write(p + "\n")
with open(os.path.join(base, "trees", "musl_files_plus_dep.list"), "w") as fp:
    for p in musl_real:
        fp.write(p + "\n")
    fp.write(os.path.realpath(os.path.join(base, "deps", "musl.d")) + "\n")
print(f"musl private depfile: {len(musl_real)} unique regular files, {sum(os.path.getsize(x) for x in musl_real)} bytes")

# Compare all 1,336 musl .o SHA-256 hashes between ref_orig and ref_priv
orig_dir = os.path.join(shm, "ref_orig", "musl")
priv_dir = os.path.join(shm, "ref_priv", "musl")
orig_os = sorted(f for f in os.listdir(orig_dir) if f.endswith(".o"))
priv_os = sorted(f for f in os.listdir(priv_dir) if f.endswith(".o"))
assert orig_os == priv_os and len(orig_os) == 1336, f"Object list mismatch: {len(orig_os)} vs {len(priv_os)}"
same = 0
diff_list = []
h_priv_all = hashlib.sha256()
for f in priv_os:
    b1 = open(os.path.join(orig_dir, f), "rb").read()
    b2 = open(os.path.join(priv_dir, f), "rb").read()
    h_priv_all.update(f.encode() + b"\0" + hashlib.sha256(b2).digest())
    if b1 == b2:
        same += 1
    else:
        diff_list.append(f)
print(f"musl .o comparison (orig vs priv): {same}/{len(orig_os)} byte-identical (diffs={len(diff_list)}: {diff_list[:10]})")
print(f"musl ref_priv combined SHA256: {h_priv_all.hexdigest()}")
with open(os.path.join(base, "deps", "ref_musl_priv.sha256"), "w") as fp:
    fp.write(h_priv_all.hexdigest() + "\n")
PY

# 5. strace containment audit on private NVMe builds (prove ZERO host system headers touched!)
"$LOCK" "audit_strace_raddbg" strace -f -e trace=%file -o "$BASE/raw/strace_raddbg_priv.log" \
  "$WFCC" "${RAD_FLAGS[@]}" \
  -I"$PRIV_RAD/raddebugger/src" -I"$PRIV_RAD/raddebugger/local" \
  -I"$PRIV_RAD/headers/gui/freetype2" -I"$PRIV_RAD/headers/gui/libpng16" \
  -isystem "$PRIV_RAD/headers/gui" -isystem "$PRIV_RAD/headers/clang" -isystem "$PRIV_RAD/headers/system" \
  "$PRIV_RAD/raddebugger/src/raddbg/raddbg_main.c" \
  -o "$SHM/out_raddbg/raddbg.o"

"$LOCK" "audit_strace_musl" bash -c '
  cd "$1"; shift
  exec strace -f -e trace=%file -o "$2" "${@:3}"
' _ "$SHM/out_musl" "$BASE/raw/strace_musl_priv.log" "$WFCC" \
  -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
  -I"$PRIV_MUSL/libc/musl/arch/x86_64" \
  -I"$PRIV_MUSL/libc/musl/arch/generic" \
  -I"$PRIV_MUSL/musl-generated/obj/src/internal" \
  -I"$PRIV_MUSL/libc/musl/src/include" \
  -I"$PRIV_MUSL/libc/musl/src/internal" \
  -I"$PRIV_MUSL/musl-generated/obj/include" \
  -I"$PRIV_MUSL/libc/musl/include" \
  -c "${MUSL_PRIV_FILES[@]}"

python3 - "$BASE" "$SHM" <<'PY'
import re, sys
base, shm = sys.argv[1:3]
for name, log, allowed in [
    ("raddbg", f"{base}/raw/strace_raddbg_priv.log", f"{base}/trees/raddbg"),
    ("musl", f"{base}/raw/strace_musl_priv.log", f"{base}/trees/musl"),
]:
    bad = []
    ok_opens = 0
    with open(log) as fp:
        for line in fp:
            m = re.search(r'openat\([^,]+,\s*"([^"]+)"', line)
            if not m:
                continue
            p = m.group(1)
            if "= -1 " in line:
                # failed probe open: must still not touch /usr or /var or .cache
                if p.startswith(("/usr/", "/var/", "/home/david/.cache")):
                    bad.append(("FAILED_HOST", p))
                continue
            ok_opens += 1
            if p.startswith((allowed, shm, "/proc/")):
                continue
            if not p.startswith("/") and name == "musl":
                # output .o created in cwd ($SHM/out_musl)
                if p.endswith(".o"):
                    continue
            bad.append(("SUCCESS_OUTSIDE", p))
    print(f"strace containment [{name}]: {ok_opens} successful openat calls, {len(bad)} outside-tree violations: {bad[:10]}")
    assert len(bad) == 0, f"Containment failed for {name}: {bad[:10]}"
PY

# 6. Flush depfiles & test evict_verify + warm_gate_bench --verify on benchpress btrfs NVMe!
sync
"$LOCK" "verify_evict_and_gate" bash -c '
  set -euo pipefail
  BASE="$1"
  "$BASE/bin/evict_verify" --list "$BASE/trees/raddbg_files_plus_dep.list" --evict
  "$BASE/bin/evict_verify" --list "$BASE/trees/musl_files_plus_dep.list" --evict
  FIRST_RAD=$(head -n 1 "$BASE/trees/raddbg_files.list")
  FIRST_MUSL=$(head -n 1 "$BASE/trees/musl_files.list")
  "$BASE/bin/warm_gate_bench" --verify "$FIRST_RAD"
  "$BASE/bin/warm_gate_bench" --verify "$FIRST_MUSL"
' _ "$BASE"

echo "STAGE_AND_VERIFY_ALL_OK"
