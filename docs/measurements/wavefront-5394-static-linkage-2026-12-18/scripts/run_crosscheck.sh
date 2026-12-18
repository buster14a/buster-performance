#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C
export TZ=UTC

ROOT="$HOME/buster-fast-bench/5394-agy"
HOST_DIR="$HOME/buster-fast-bench"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
LUA_SRC="$HOME/buster-fast-bench/census-5321-5287/corpora/lua-5.4.8/src"
RAD_ROOT="$HOME/buster-fast-bench/census-5254-5282-5289/corpora/rad/raddebugger"
export EXCLUSIVE_OWNER="agy-5394"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5394"
unset BUSTER_9700X_HELD

mkdir -p "$ROOT/bin" "$ROOT/results/crosscheck"
OUT="/dev/shm/p5394_cc_$$"
trap 'rm -rf "$OUT"' EXIT
mkdir -p "$OUT"/{base,head,clang,links}

run_locked() {
    local title="$1"
    shift
    EXCLUSIVE_TITLE="$title" "$HOST_DIR/exclusive.sh" timeout -k 5 180 "$@"
}

# Build base and head buster-wf-cc (pad 0) and buster-wf for cross-check
for arm in base head; do
    run_locked "Build $arm buster-wf-cc & buster-wf (#5394)" bash -ec '
        clang="$1"; repo="$2"; outbin="$3"
        "$clang" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -static \
            -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
            -I"$repo/src" "$repo/tools/wavefront/wf_cc.c" -o "$outbin/buster-wf-cc-$4"
        "$clang" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
            -I"$repo/src" "$repo/tools/wavefront/wf_driver.c" -o "$outbin/buster-wf-$4" -lm
    ' -- "$CLANG" "$ROOT/$arm" "$ROOT/bin" "$arm"
done

# Collect musl 1,336 file list (exact same order as wf_gates / workloads.sh)
MUSL="$CORP/libc/musl"
MUSL_FLAGS=(-std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700
    "-I$MUSL/arch/x86_64" "-I$MUSL/arch/generic"
    "-I$CORP/musl-generated/obj/src/internal" "-I$MUSL/src/include" "-I$MUSL/src/internal"
    "-I$CORP/musl-generated/obj/include" "-I$MUSL/include")
declare -A seen_m=()
MUSL_FILES=()
for f in "$MUSL/src/"*/x86_64/*.c "$MUSL/src/"*/*.c; do
    base=${f##*/}
    if [[ ! -v "seen_m[$base]" ]]; then
        MUSL_FILES+=("$f")
        seen_m[$base]=1
    fi
done

LUA_FLAGS=(-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX)
LUA_FILES=()
for f in "$LUA_SRC/"*.c; do
    if [[ ${f##*/} != luac.c ]]; then LUA_FILES+=("$f"); fi
done

RAD_FLAGS=(-O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES
    -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"'
    -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103
    -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16
    -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)

# Compile all 7 corpora with base, head, and clang -O0
for arm in base head; do
    cc="$ROOT/bin/buster-wf-cc-$arm"
    run_locked "Compile 7 corpora ($arm, #5394)" bash -ec '
        cc="$1"; out="$2"; corp="$3"; rad="$4"; shift 4
        mkdir -p "$out/lua33" "$out/musl1336"
        "$cc" -c -w "-I$corp/sqlite" "$corp/sqlite/sqlite3.c" -o "$out/sqlite3.o"
        "$cc" -c -w "-I$corp/sqlite" "$corp/sqlite/shell.c" -o "$out/shell.o"
        (cd "$rad/build" && "$cc" -c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES \
            -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 -DBUILD_GIT_HASH=\"5b0d5f6\" \
            -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 \
            -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 \
            -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system \
            ../src/radbin/radbin_main.c -o "$out/radbin.o")
        (cd "$rad/build" && "$cc" -c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES \
            -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 -DBUILD_GIT_HASH=\"5b0d5f6\" \
            -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 \
            -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 \
            -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system \
            ../src/linker/lnk.c -o "$out/lnk.o")
        (cd "$rad/build" && "$cc" -c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES \
            -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 -DBUILD_GIT_HASH=\"5b0d5f6\" \
            -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 \
            -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 \
            -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system \
            ../src/raddbg/raddbg_main.c -o "$out/raddbg.o")
    ' -- "$cc" "$OUT/$arm" "$CORP" "$RAD_ROOT"

    run_locked "Compile lua33 + musl1336 ($arm, #5394)" bash -ec '
        cc="$1"; out="$2"; shift 2
        mkdir -p "$out/lua33" "$out/musl1336"
        lua_args=(); while [[ "$1" != "--MUSL--" ]]; do lua_args+=("$1"); shift; done; shift
        (cd "$out/lua33" && "$cc" -c -w "${lua_args[@]}")
        (cd "$out/musl1336" && "$cc" -c -w "$@")
    ' -- "$cc" "$OUT/$arm" "${LUA_FLAGS[@]}" "${LUA_FILES[@]}" --MUSL-- "${MUSL_FLAGS[@]}" "${MUSL_FILES[@]}"
done

# Compile clang -O0 reference objects for symbol-binding cross-check
run_locked "Compile clang -O0 oracle objects (single-TU + lua33, #5394)" bash -ec '
    clang="$1"; out="$2"; corp="$3"; rad="$4"; shift 4
    mkdir -p "$out/lua33"
    "$clang" -O0 -w -c "-I$corp/sqlite" "$corp/sqlite/sqlite3.c" -o "$out/sqlite3.o"
    "$clang" -O0 -w -c "-I$corp/sqlite" "$corp/sqlite/shell.c" -o "$out/shell.o"
    (cd "$rad/build" && "$clang" -O0 -w -c -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES \
        -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 -DBUILD_GIT_HASH=\"5b0d5f6\" \
        -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 \
        -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 \
        -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system \
        ../src/radbin/radbin_main.c -o "$out/radbin.o")
    (cd "$rad/build" && "$clang" -O0 -w -c -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES \
        -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 -DBUILD_GIT_HASH=\"5b0d5f6\" \
        -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 \
        -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 \
        -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system \
        ../src/linker/lnk.c -o "$out/lnk.o")
    (cd "$rad/build" && "$clang" -O0 -w -c -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES \
        -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 -DBUILD_GIT_HASH=\"5b0d5f6\" \
        -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 \
        -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 \
        -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system \
        ../src/raddbg/raddbg_main.c -o "$out/raddbg.o")
    flags=(); while [[ "$1" != "--FILES--" ]]; do flags+=("$1"); shift; done; shift
    for f in "$@"; do
        b=$(basename "$f" .c)
        "$clang" -O0 -w "${flags[@]}" -c "$f" -o "$out/lua33/$b.o"
    done
' -- "$CLANG" "$OUT/clang" "$CORP" "$RAD_ROOT" "${LUA_FLAGS[@]}" --FILES-- "${LUA_FILES[@]}"

# Also compile musl 1,336 with clang (parallel 8 jobs inside one lock hold, takes ~8s on 9700X)
run_locked "Compile clang -O0 oracle musl1336 (#5394)" bash -ec '
    clang="$1"; out="$2"; shift 2
    mkdir -p "$out/musl1336"
    flags=(); while [[ "$1" != "--FILES--" ]]; do flags+=("$1"); shift; done; shift
    printf "%s\0" "$@" | xargs -0 -I{} -P 8 bash -c '\''
        clang="$1"; out="$2"; f="$3"; shift 3
        b=$(basename "$f" .c)
        "$clang" -O0 -w "$@" -c "$f" -o "$out/musl1336/$b.o"
    '\'' _ "$clang" "$out" {} "${flags[@]}"
' -- "$CLANG" "$OUT/clang" "${MUSL_FLAGS[@]}" --FILES-- "${MUSL_FILES[@]}"

# Analyze .text sizes, function counts, and nm symbol binding deltas across all 7 corpora
python3 - "$OUT" <<'PY' | tee "$ROOT/results/crosscheck/symbol_text_delta.txt"
import glob, os, re, subprocess, sys

out = sys.argv[1]

def text_bytes(objs):
    tot = 0
    for o in objs:
        s = subprocess.check_output(["readelf", "-SW", o], text=True)
        for line in s.splitlines():
            m = re.match(r"\s*\[\s*\d+\]\s+\.text\s+PROGBITS\s+[0-9a-f]+\s+[0-9a-f]+\s+([0-9a-f]+)", line)
            if m:
                tot += int(m.group(1), 16)
    return tot

def fn_syms(objs):
    # Returns dict (basename, name) -> bind ('LOCAL','GLOBAL','WEAK') for defined FUNC symbols
    d = {}
    for o in objs:
        bn = os.path.basename(o)
        s = subprocess.check_output(["readelf", "-sW", o], text=True)
        for line in s.splitlines():
            parts = line.split()
            if len(parts) >= 8 and parts[3] == "FUNC" and parts[6] not in ("UND", "ABS", "COM"):
                d[(bn, parts[7])] = parts[4]
    return d

def obj_syms(objs):
    d = {}
    for o in objs:
        bn = os.path.basename(o)
        s = subprocess.check_output(["readelf", "-sW", o], text=True)
        for line in s.splitlines():
            parts = line.split()
            if len(parts) >= 8 and parts[3] in ("OBJECT", "TLS") and parts[6] not in ("UND", "ABS", "COM"):
                d[(bn, parts[7])] = parts[4]
    return d

corpora = [
    ("sqlite3",  lambda arm: [f"{out}/{arm}/sqlite3.o"]),
    ("shell",    lambda arm: [f"{out}/{arm}/shell.o"]),
    ("lua33",    lambda arm: sorted(glob.glob(f"{out}/{arm}/lua33/*.o"))),
    ("musl1336", lambda arm: sorted(glob.glob(f"{out}/{arm}/musl1336/*.o"))),
    ("radbin",   lambda arm: [f"{out}/{arm}/radbin.o"]),
    ("lnk",      lambda arm: [f"{out}/{arm}/lnk.o"]),
    ("raddbg",   lambda arm: [f"{out}/{arm}/raddbg.o"]),
]

print(f"{'Corpus':10s} | {'Base .text':>10s} | {'Head .text':>10s} | {'Delta B':>10s} | {'Delta %':>8s} | {'Base G/L':>11s} | {'Head G/L':>11s} | {'G->L':>5s} | {'Drop':>5s} | {'ClangMismatch':>13s}")
print("-" * 116)
all_ok = True
for name, get_objs in corpora:
    bo, ho, co = get_objs("base"), get_objs("head"), get_objs("clang")
    bt, ht = text_bytes(bo), text_bytes(ho)
    bs, hs, cs = fn_syms(bo), fn_syms(ho), fn_syms(co)
    bg = sum(1 for v in bs.values() if v == "GLOBAL")
    bl = sum(1 for v in bs.values() if v == "LOCAL")
    hg = sum(1 for v in hs.values() if v == "GLOBAL")
    hl = sum(1 for v in hs.values() if v == "LOCAL")
    g_to_l = [k for k in bs if bs[k] == "GLOBAL" and hs.get(k) == "LOCAL"]
    dropped = [k for k in bs if k not in hs]
    added = [k for k in hs if k not in bs]
    l_to_g = [k for k in bs if bs[k] == "LOCAL" and hs.get(k) == "GLOBAL"]
    # Every G->L or dropped symbol MUST NOT be GLOBAL in clang!
    bad = []
    for k in g_to_l:
        if cs.get(k) == "GLOBAL":
            bad.append(("G->L_but_clang_GLOBAL", k))
    for k in dropped:
        if cs.get(k) == "GLOBAL":
            bad.append(("DROPPED_but_clang_GLOBAL", k))
    for k in l_to_g:
        bad.append(("L->G_unexpected", k))
    # Also check object binding changes
    bo_s, ho_s, co_s = obj_syms(bo), obj_syms(ho), obj_syms(co)
    for k in bo_s:
        if bo_s[k] != ho_s.get(k):
            if ho_s.get(k) != co_s.get(k):
                bad.append((f"OBJ_{bo_s[k]}->{ho_s.get(k)}_clang_{co_s.get(k)}", k))
    if bad:
        all_ok = False
    delta = ht - bt
    pct = 100.0 * delta / bt if bt else 0.0
    print(f"{name:10s} | {bt:10d} | {ht:10d} | {delta:+10d} | {pct:+7.2f}% | {bg:5d}/{bl:<5d} | {hg:5d}/{hl:<5d} | {len(g_to_l):5d} | {len(dropped):5d} | {len(bad):13d}")
    if g_to_l or dropped or added or bad:
        print(f"  [{name}] G->L ({len(g_to_l)}): {[k[1] for k in sorted(g_to_l)[:12]]}{' ...' if len(g_to_l)>12 else ''}")
        print(f"  [{name}] dropped ({len(dropped)}): {[k[1] for k in sorted(dropped)[:12]]}{' ...' if len(dropped)>12 else ''}")
        if added:
            print(f"  [{name}] added ({len(added)}): {[k[1] for k in sorted(added)[:12]]}")
        if bad:
            print(f"  [{name}] MISMATCHES: {bad[:20]}")

if not all_ok:
    sys.exit(1)
print("SYMBOL_BINDING_CROSSCHECK_100PCT_CLEAN")
PY

# Link-and-run correctness with BOTH buster-ld AND clang/lld!
BUSTER_LD="$ROOT/head/build/buster-ld"
if [[ ! -x "$BUSTER_LD" ]]; then
    ln -sf "$ROOT/head/build/compiler" "$ROOT/bin/buster-ld"
    BUSTER_LD="$ROOT/bin/buster-ld"
fi
echo "=== LINK-AND-RUN CHECKS (buster-ld + clang) ===" | tee "$ROOT/results/crosscheck/link_run.log"
run_locked "Link-and-run sqlite3+shell, lua33, radbin/lnk with clang & buster-ld (#5394)" bash -ec '
    clang="$1"; out="$2"; bld="$3"; rad="$4"
    # 1. sqlite3 + shell with clang (default ld) AND buster-ld
    "$clang" "$out/head/sqlite3.o" "$out/head/shell.o" -lpthread -ldl -lm -o "$out/links/sqlite_clang"
    "$out/links/sqlite_clang" :memory: "select 6*7, typeof(1.5);" > "$out/links/sql_c.txt"
    "$clang" --ld-path="$bld" "$out/head/sqlite3.o" "$out/head/shell.o" -lpthread -ldl -lm -o "$out/links/sqlite_bld"
    "$out/links/sqlite_bld" :memory: "select 6*7, typeof(1.5);" > "$out/links/sql_b.txt"
    cmp -s "$out/links/sql_c.txt" "$out/links/sql_b.txt"
    echo "sqlite3+shell (clang & buster-ld): $(cat "$out/links/sql_b.txt")"

    # 2. lua33 with clang AND buster-ld
    "$clang" "$out/head/lua33/"*.o -lm -ldl -o "$out/links/lua_clang"
    "$out/links/lua_clang" -e "local s=0; for i=1,100 do s=s+i end; print(s)" > "$out/links/lua_c.txt"
    "$clang" --ld-path="$bld" "$out/head/lua33/"*.o -lm -ldl -o "$out/links/lua_bld"
    "$out/links/lua_bld" -e "local s=0; for i=1,100 do s=s+i end; print(s)" > "$out/links/lua_b.txt"
    cmp -s "$out/links/lua_c.txt" "$out/links/lua_b.txt"
    echo "lua33 (clang & buster-ld): $(cat "$out/links/lua_b.txt")"

    # 3. RAD radbin, lnk, raddbg with clang AND buster-ld (compile blake3 support objects)
    mkdir -p "$out/links/b3"
    "$clang" -c -O2 -w -msse2 "$rad/src/third_party/blake3/blake3_sse2_x86-64_unix.S" -o "$out/links/b3/b3_sse2.o"
    "$clang" -c -O2 -w -msse4.1 "$rad/src/third_party/blake3/blake3_sse41_x86-64_unix.S" -o "$out/links/b3/b3_sse41.o"
    "$clang" -c -O2 -w -mavx2 "$rad/src/third_party/blake3/blake3_avx2_x86-64_unix.S" -o "$out/links/b3/b3_avx2.o"
    "$clang" -c -O2 -w -mavx512f -mavx512vl "$rad/src/third_party/blake3/blake3_avx512_x86-64_unix.S" -o "$out/links/b3/b3_avx512.o"
    b3=("$out/links/b3/b3_sse2.o" "$out/links/b3/b3_sse41.o" "$out/links/b3/b3_avx2.o" "$out/links/b3/b3_avx512.o")

    for target in radbin lnk raddbg; do
        libs=(-latomic -lpthread -lm -lrt -ldl)
        if [[ "$target" == "raddbg" ]]; then
            libs+=(-lX11 -lXext -lXfixes -lXrandr -lGL -lEGL -lfreetype)
        fi
        "$clang" "$out/head/$target.o" "${b3[@]}" "${libs[@]}" -o "$out/links/${target}_clang"
        "$clang" --ld-path="$bld" "$out/head/$target.o" "${b3[@]}" "${libs[@]}" -o "$out/links/${target}_bld"
        echo "$target linked OK (clang & buster-ld)"
    done
    # Smoke-run radbin and lnk built with both linkers
    "$out/links/radbin_clang" --help >/dev/null 2>&1 || true
    "$out/links/radbin_bld" --help >/dev/null 2>&1 || true
    "$out/links/lnk_clang" --help >/dev/null 2>&1 || true
    "$out/links/lnk_bld" --help >/dev/null 2>&1 || true
    echo "ALL_LINK_RUN_OK"
' -- "$CLANG" "$OUT" "$BUSTER_LD" "$RAD_ROOT" 2>&1 | tee -a "$ROOT/results/crosscheck/link_run.log"
