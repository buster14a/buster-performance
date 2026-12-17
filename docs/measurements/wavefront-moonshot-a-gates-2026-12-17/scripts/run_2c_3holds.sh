#!/usr/bin/env bash
# Lean 3-hold Sub-Gate 2C (#5307) benchpress validation script:
#   Hold 1 (~9 s): build C tools + musl 1,336 batch windows (W in {1,4,16,64,all}, 5-cohort, 1-file edit)
#   Hold 2 (~2 s): Lua 33 batch windows (W in {1,4,16,all}, 2-cohort, 1-file edit)
#   Hold 3 (~4 s): GNU Make 4.4.1 $? stamp rule vs traditional per-object & $(file >>manifest) prototype
set -euo pipefail
export LC_ALL=C
export TZ=UTC

ROOT="${ROOT:-$HOME/buster-fast-bench/moonshot-a-agy}"
HOST="$HOME/buster-fast-bench"
RES="$ROOT/results/2c"
mkdir -p "$RES"

export EXCLUSIVE_OWNER="agy-moonshot-a"
export EXCLUSIVE_TITLE="Moonshot A Sub-Gate 2C (#5307): Make build-graph replay"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5307"
unset BUSTER_9700X_HELD

CC="$ROOT/buster/build/buster-wf-cc"
CLANG=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
ELAPSED="$ROOT/bin/elapsed"
BEXEC="$ROOT/bin/batch_exec_5307"
REPLAY="$ROOT/bin/replay_5307"

CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
LUA_DIR="$HOST/wf-ceiling-agy/corpora/lua/lua-5.4.8/src"

run_locked() {
    "$HOST/exclusive.sh" timeout -k 5 120 bash -ec '
        test "$BUSTER_9700X_HELD" = 1
        grep -q "FLOCK.*WRITE" /proc/$$/fdinfo/9
        exec taskset -c 2 "$@"
    ' -- "$@"
}

WORK=$(mktemp -d /dev/shm/wf_moonshot_2c_XXXXXXXX)
trap 'cd "$ROOT"; rm -rf -- "$WORK"' EXIT

: > "$RES/host_activity.txt"
: > "$RES/batch_windows_9700x.txt"
: > "$RES/gnu_make_9700x.txt"
: > "$RES/musl_header_fanout.txt"

# Stage all plans + Makefiles in tmpfs BEFORE taking locks (zero lock time spent in Python!)
python3 - "$CORP/provenance/musl-header-traces.txt" "$HOST/wf-ceiling-agy/corpora/musl1336.list" "$RES/musl_hdr_summary.json" <<'PY' > "$RES/musl_header_fanout.txt"
import json, os, sys
from collections import defaultdict

trace_path, list_path, out_json = sys.argv[1], sys.argv[2], sys.argv[3]
musl_list = [l.strip() for l in open(list_path) if l.strip()]
rel_set = {}
for idx, f in enumerate(musl_list):
    rel = f[f.index("/libc/musl/") + len("/libc/musl/"):]
    rel_set[rel] = idx

hdr_to_units = defaultdict(set)
cur_unit = None
matched_units = set()
with open(trace_path, "r", errors="replace") as fh:
    for line in fh:
        s = line.strip()
        if not s:
            continue
        if "\t" in s:
            parts = s.split("\t")
            u_idx = None
            h_path = None
            for p in parts:
                if "libc/musl/" in p:
                    sub = p[p.index("libc/musl/") + len("libc/musl/"):]
                    if sub in rel_set:
                        u_idx = rel_set[sub]
                    elif sub.endswith(".h"):
                        h_path = sub
                elif "musl-generated/" in p and p.endswith(".h"):
                    h_path = p[p.index("musl-generated/") + len("musl-generated/"):]
            if u_idx is not None and h_path is not None:
                matched_units.add(u_idx)
                hdr_to_units[h_path].add(u_idx)
        else:
            if "libc/musl/" in s and s.endswith(".c"):
                sub = s[s.index("libc/musl/") + len("libc/musl/"):]
                cur_unit = rel_set.get(sub, None)
                if cur_unit is not None:
                    matched_units.add(cur_unit)
            elif cur_unit is not None and (".h" in s):
                path = s.lstrip(". ")
                if "libc/musl/" in path:
                    h = path[path.index("libc/musl/") + len("libc/musl/"):]
                    hdr_to_units[h].add(cur_unit)
                elif "musl-generated/" in path:
                    h = path[path.index("musl-generated/") + len("musl-generated/"):]
                    hdr_to_units[h].add(cur_unit)

print(f"Matched musl units in header trace: {len(matched_units)} / {len(musl_list)}")
print(f"Distinct musl headers observed: {len(hdr_to_units)}")
ranked = sorted(((len(u), h) for h, u in hdr_to_units.items()), reverse=True)
print("Top 25 musl headers by TU fanout:")
for cnt, h in ranked[:25]:
    print(f"  {cnt:4d} / {len(musl_list)}  {h}")
counts = sorted(len(u) for u in hdr_to_units.values())
if counts:
    n = len(counts)
    print(f"Header fanout stats: min={counts[0]} p25={counts[n//4]} median={counts[n//2]} p75={counts[(3*n)//4]} p90={counts[(9*n)//10]} max={counts[-1]}")
    picks = {}
    for target_h in [
        "include/features.h",
        "obj/include/bits/alltypes.h",
        "src/internal/libc.h",
        "src/internal/stdio_impl.h",
        "src/internal/pthread_impl.h",
        "src/internal/locale_impl.h",
        "src/internal/libm.h",
        "include/unistd.h",
        "include/string.h",
        "include/errno.h",
        "obj/src/internal/version.h",
    ]:
        if target_h in hdr_to_units:
            picks[target_h] = sorted(hdr_to_units[target_h])
    for cnt, h in ranked[:5]:
        picks.setdefault(h, sorted(hdr_to_units[h]))
    json.dump({"matched_units": len(matched_units), "total_headers": len(hdr_to_units), "picks": picks}, open(out_json, "w"))
PY

python3 - "$CC" "$CORP" "$HOST/wf-ceiling-agy/corpora" "$WORK" <<'PY'
import fnmatch, os, sys
cc, corp, fixtures, work = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4]

m = f"{corp}/libc/musl"
musl_flags = [
    "-c", "-w", "-std=c99", "-nostdinc", "-ffreestanding", "-D_XOPEN_SOURCE=700",
    f"-I{m}/arch/x86_64", f"-I{m}/arch/generic",
    f"-I{corp}/musl-generated/obj/src/internal", f"-I{m}/src/include", f"-I{m}/src/internal",
    f"-I{corp}/musl-generated/obj/include", f"-I{m}/include"
]
lua_flags = ["-c", "-w", "-std=gnu99", "-DLUA_COMPAT_5_3", "-DLUA_USE_LINUX"]

musl_files = [l.strip() for l in open(f"{fixtures}/musl1336.list") if l.strip()]
lua_files = [l.strip() for l in open(f"{fixtures}/lua33.list") if l.strip()]

def write_plan(path, outdir, batches, base_flags):
    os.makedirs(outdir, exist_ok=True)
    with open(path, "w") as f:
        f.write(f"@dir={outdir}\n")
        for b in batches:
            f.write(cc + "\n")
            for fl in base_flags:
                f.write(fl + "\n")
            for src in b:
                f.write(src + "\n")
            f.write("---\n")

def chunk(lst, w):
    if w <= 0: return [lst] if lst else []
    return [lst[i:i+w] for i in range(0, len(lst), w)]

for wname, w in [("1", 1), ("4", 4), ("16", 16), ("64", 64), ("all", 0)]:
    write_plan(f"{work}/plan_musl_uniform_W{wname}.txt", f"{work}/out_musl_u_{wname}", chunk(musl_files, w), musl_flags)

cohorts = {"BASE": [], "O3": [], "NOSSP": [], "O3_MEMOPS": [], "O3_MEMOPS_NOSSP": []}
for fpath in musl_files:
    rel = fpath[fpath.index("/libc/musl/") + len("/libc/musl/"):]
    sub = rel[len("src/"):]
    base = os.path.basename(rel)
    opt = any(fnmatch.fnmatch(sub, p) for p in ("internal/*.c", "malloc/*.c", "string/*.c"))
    memops = base in ("memcpy.c", "memmove.c", "memcmp.c", "memset.c")
    nossp = base in ("__libc_start_main.c", "__init_tls.c", "__stack_chk_fail.c", "__set_thread_area.c", "memset.c", "memcpy.c")
    if opt and memops and nossp: cohorts["O3_MEMOPS_NOSSP"].append(fpath)
    elif opt and memops: cohorts["O3_MEMOPS"].append(fpath)
    elif nossp: cohorts["NOSSP"].append(fpath)
    elif opt: cohorts["O3"].append(fpath)
    else: cohorts["BASE"].append(fpath)

for wname, w in [("4", 4), ("16", 16), ("64", 64), ("all", 0)]:
    batches = []
    for k in ["BASE", "O3", "NOSSP", "O3_MEMOPS", "O3_MEMOPS_NOSSP"]:
        batches.extend(chunk(cohorts[k], w))
    write_plan(f"{work}/plan_musl_cohorts_W{wname}.txt", f"{work}/out_musl_c_{wname}", batches, musl_flags)

for tag, rel_target in [("printf", "src/stdio/printf.c"), ("strlen", "src/string/strlen.c"), ("sin", "src/math/sin.c")]:
    hit = [f for f in musl_files if f.endswith("/" + rel_target)]
    if hit:
        write_plan(f"{work}/plan_musl_1file_{tag}.txt", f"{work}/out_musl_1_{tag}", [hit], musl_flags)

for wname, w in [("1", 1), ("4", 4), ("16", 16), ("all", 0)]:
    write_plan(f"{work}/plan_lua_uniform_W{wname}.txt", f"{work}/out_lua_u_{wname}", chunk(lua_files, w), lua_flags)

lua_cm = [f for f in lua_files if os.path.basename(f) in ("llex.c", "lparser.c", "lcode.c")]
lua_rest = [f for f in lua_files if f not in lua_cm]
write_plan(f"{work}/plan_lua_2cohort_Wall.txt", f"{work}/out_lua_2c_all", [lua_rest, lua_cm], lua_flags)

for tag, name in [("lapi", "lapi.c"), ("lvm", "lvm.c")]:
    hit = [f for f in lua_files if os.path.basename(f) == name]
    if hit:
        write_plan(f"{work}/plan_lua_1file_{tag}.txt", f"{work}/out_lua_1_{tag}", [hit], lua_flags)
PY

# Prepare GNU Make test directories in tmpfs (outside locks)
mkdir -p "$WORK/make_lua_trad" "$WORK/make_lua_stamp" "$WORK/make_lua_fileop" \
         "$WORK/make_musl_trad" "$WORK/make_musl_stamp" "$WORK/musl_src_copy"
cp -a "$LUA_DIR/"*.c "$LUA_DIR/"*.h "$WORK/make_lua_trad/"
cp -a "$LUA_DIR/"*.c "$LUA_DIR/"*.h "$WORK/make_lua_stamp/"
cp -a "$LUA_DIR/"*.c "$LUA_DIR/"*.h "$WORK/make_lua_fileop/"
rm -f "$WORK/make_lua_trad/luac.c" "$WORK/make_lua_stamp/luac.c" "$WORK/make_lua_fileop/luac.c"

cat > "$WORK/make_lua_trad/Makefile" <<MK_TRAD
CC := $CC
CFLAGS := -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX
SRCS := \$(sort \$(wildcard *.c))
OBJS := \$(SRCS:.c=.o)
all: \$(OBJS)
%.o: %.c
	@\$(CC) \$(CFLAGS) -c \$< -o \$@
MK_TRAD
cat > "$WORK/make_lua_stamp/Makefile" <<MK_STAMP
CC := $CC
CFLAGS := -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX
SRCS := \$(sort \$(wildcard *.c))
all: .compile.stamp
.compile.stamp: \$(SRCS)
	@\$(CC) \$(CFLAGS) -c \$?
	@touch \$@
MK_STAMP
cat > "$WORK/make_lua_fileop/Makefile" <<'MK_FILEOP'
SRCS := $(sort $(wildcard *.c))
OBJS := $(SRCS:.c=.o)
all: .batch_done
.PHONY: .reset_manifest
.reset_manifest:
	$(file >batch.manifest,)
%.o: %.c | .reset_manifest
	$(file >>batch.manifest,$< $@ $@.d)
lcode.o ldebug.o ldo.o lparser.o: lcode.h
.batch_done: $(OBJS)
	@wc -l batch.manifest
MK_FILEOP

m="$CORP/libc/musl"
MUSL_CFLAGS="-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$m/arch/x86_64 -I$m/arch/generic -I$CORP/musl-generated/obj/src/internal -I$m/src/include -I$m/src/internal -I$CORP/musl-generated/obj/include -I$m/include"
python3 - "$HOST/wf-ceiling-agy/corpora/musl1336.list" "$WORK/musl_src_copy" "$WORK/make_musl_trad/Makefile" "$WORK/make_musl_stamp/Makefile" "$CC" "$MUSL_CFLAGS" <<'PY'
import os, shutil, sys
lst, src_copy, mk_trad, mk_stamp, cc, cflags = sys.argv[1:]
files = [l.strip() for l in open(lst) if l.strip()]
local_srcs = []
for f in files:
    rel = f[f.index("/libc/musl/") + len("/libc/musl/"):]
    dst = os.path.join(src_copy, rel)
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    shutil.copy2(f, dst)
    local_srcs.append((rel, dst))
with open(mk_trad, "w") as f:
    f.write(f"CC := {cc}\nCFLAGS := {cflags}\n")
    objs = [os.path.basename(rel)[:-2] + ".o" for rel, _ in local_srcs]
    f.write("OBJS := " + " ".join(objs) + "\nall: $(OBJS)\n")
    for (rel, dst), o in zip(local_srcs, objs):
        f.write(f"{o}: {dst}\n\t@$(CC) $(CFLAGS) -c $< -o $@\n")
with open(mk_stamp, "w") as f:
    f.write(f"CC := {cc}\nCFLAGS := {cflags}\n")
    f.write("SRCS := " + " ".join(dst for _, dst in local_srcs) + "\n")
    f.write("all: .compile.stamp\n.compile.stamp: $(SRCS)\n\t@$(CC) $(CFLAGS) -c $?\n\t@touch $@\n")
PY

# Hold 1 (~9 s): build C tools + run musl 1,336 batch windows
run_locked bash -ec '
    CLANG="$1"; ROOT="$2"; WORK="$3"; RES="$4"; BEXEC="$5"; REPLAY="$6"
    {
        echo "=== HOST ACTIVITY 2c_start ($(date -u +%FT%TZ)) ==="
        cat /proc/loadavg
        ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
        make --version | head -2
    } >> "$RES/host_activity.txt" 2>&1
    "$CLANG" -O2 -Wall -Wextra -Werror "$ROOT/scripts/batch_exec_5307.c" -o "$BEXEC"
    "$CLANG" -O2 -Wall -Wextra -Werror "$ROOT/scripts/replay_5307.c" -o "$REPLAY" -lm
    run_w() {
        local lbl="$1" reps="$2" plan="$3" man="$4" dep="$5"
        if [[ "$dep" != "-" ]]; then rm -rf "$dep"; mkdir -p "$dep"; fi
        printf "WIN %s | %s\n" "$lbl" "$("$BEXEC" "$reps" "$plan" "$man" "$dep")"
    }
    for w in 1 4 16 64 all; do
        reps=5; [[ "$w" == 1 ]] && reps=3
        run_w "musl_uniform_W${w}_bare"    "$reps" "$WORK/plan_musl_uniform_W${w}.txt" "-" "-"
        run_w "musl_uniform_W${w}_man_dep" "$reps" "$WORK/plan_musl_uniform_W${w}.txt" "$WORK/man.bin" "$WORK/dep_tmp"
    done
    for w in 4 16 64 all; do
        run_w "musl_5cohort_W${w}_bare"    5 "$WORK/plan_musl_cohorts_W${w}.txt" "-" "-"
        run_w "musl_5cohort_W${w}_man_dep" 5 "$WORK/plan_musl_cohorts_W${w}.txt" "$WORK/man.bin" "$WORK/dep_tmp"
    done
    for tag in printf strlen sin; do
        run_w "musl_1file_${tag}_bare"    11 "$WORK/plan_musl_1file_${tag}.txt" "-" "-"
        run_w "musl_1file_${tag}_man_dep" 11 "$WORK/plan_musl_1file_${tag}.txt" "$WORK/man.bin" "$WORK/dep_tmp"
    done
' -- "$CLANG" "$ROOT" "$WORK" "$RES" "$BEXEC" "$REPLAY" >> "$RES/batch_windows_9700x.txt" 2>&1

# Hold 2 (~2 s): run Lua 33 batch windows
run_locked bash -ec '
    WORK="$1"; BEXEC="$2"
    run_w() {
        local lbl="$1" reps="$2" plan="$3" man="$4" dep="$5"
        if [[ "$dep" != "-" ]]; then rm -rf "$dep"; mkdir -p "$dep"; fi
        printf "WIN %s | %s\n" "$lbl" "$("$BEXEC" "$reps" "$plan" "$man" "$dep")"
    }
    for w in 1 4 16 all; do
        run_w "lua_uniform_W${w}_bare"    7 "$WORK/plan_lua_uniform_W${w}.txt" "-" "-"
        run_w "lua_uniform_W${w}_man_dep" 7 "$WORK/plan_lua_uniform_W${w}.txt" "$WORK/man.bin" "$WORK/dep_tmp"
    done
    run_w "lua_2cohort_Wall_bare"    7 "$WORK/plan_lua_2cohort_Wall.txt" "-" "-"
    run_w "lua_2cohort_Wall_man_dep" 7 "$WORK/plan_lua_2cohort_Wall.txt" "$WORK/man.bin" "$WORK/dep_tmp"
    for tag in lapi lvm; do
        run_w "lua_1file_${tag}_bare"    11 "$WORK/plan_lua_1file_${tag}.txt" "-" "-"
        run_w "lua_1file_${tag}_man_dep" 11 "$WORK/plan_lua_1file_${tag}.txt" "$WORK/man.bin" "$WORK/dep_tmp"
    done
' -- "$WORK" "$BEXEC" >> "$RES/batch_windows_9700x.txt" 2>&1

# Hold 3 (~5 s): GNU Make 4.4.1 $? stamp rule vs traditional + $(file >>manifest) verification
run_locked bash -ec '
    WORK="$1"; RES="$2"; ELAPSED="$3"
    tmk() {
        local lbl="$1" dir="$2" prep="$3" reps="$4"
        echo "=== MAKE $lbl ==="
        cd "$dir"
        for r in $(seq 0 "$reps"); do
            eval "$prep"
            "$ELAPSED" /usr/bin/make -s all
        done
    }
    tmk "lua33_trad_clean"   "$WORK/make_lua_trad"  "rm -f *.o" 5
    tmk "lua33_stamp_clean"  "$WORK/make_lua_stamp" "rm -f *.o .compile.stamp" 5
    tmk "lua33_stamp_noop"   "$WORK/make_lua_stamp" "true" 5
    tmk "lua33_stamp_1edit"  "$WORK/make_lua_stamp" "touch -d \"2026-01-01 00:00:00\" *.c *.h && touch -d \"2026-01-01 00:00:05\" .compile.stamp && touch -d \"2026-01-01 00:00:10\" lapi.c" 5
    tmk "lua33_trad_1edit"   "$WORK/make_lua_trad"  "touch -d \"2026-01-01 00:00:00\" *.c *.h && touch -d \"2026-01-01 00:00:05\" *.o && touch -d \"2026-01-01 00:00:10\" lapi.c" 5

    cd "$WORK/make_lua_stamp"
    touch -d "2026-01-01 00:00:00" *.c *.h && touch -d "2026-01-01 00:00:05" .compile.stamp && touch -d "2026-01-01 00:00:10" lapi.c
    echo "=== VERIFY lua33_stamp_1edit dry-run ==="
    /usr/bin/make -n all

    tmk "musl1336_trad_clean"  "$WORK/make_musl_trad"  "rm -f *.o" 3
    tmk "musl1336_stamp_clean" "$WORK/make_musl_stamp" "rm -f *.o .compile.stamp" 5
    tmk "musl1336_stamp_noop"  "$WORK/make_musl_stamp" "true" 5
    tmk "musl1336_stamp_1edit" "$WORK/make_musl_stamp" "find $WORK/musl_src_copy -name \"*.c\" -exec touch -d \"2026-01-01 00:00:00\" {} + && touch -d \"2026-01-01 00:00:05\" .compile.stamp && touch -d \"2026-01-01 00:00:10\" $WORK/musl_src_copy/src/stdio/printf.c" 5
    tmk "musl1336_trad_1edit"  "$WORK/make_musl_trad"  "find $WORK/musl_src_copy -name \"*.c\" -exec touch -d \"2026-01-01 00:00:00\" {} + && touch -d \"2026-01-01 00:00:05\" *.o && touch -d \"2026-01-01 00:00:10\" $WORK/musl_src_copy/src/stdio/printf.c" 5

    cd "$WORK/make_musl_stamp"
    find "$WORK/musl_src_copy" -name "*.c" -exec touch -d "2026-01-01 00:00:00" {} +
    touch -d "2026-01-01 00:00:05" .compile.stamp
    touch -d "2026-01-01 00:00:10" "$WORK/musl_src_copy/src/stdio/printf.c"
    echo "=== VERIFY musl1336_stamp_1edit dry-run ==="
    /usr/bin/make -n all

    cd "$WORK/make_lua_fileop"
    echo "=== VERIFY GNU Make 4.4.1 \$(file >>manifest) clean & header edit (lcode.h -> 4 units) ==="
    /usr/bin/make -s all
    touch -d "2026-01-01 00:00:00" *.c *.h
    for f in *.c; do touch -d "2026-01-01 00:00:05" "${f%.c}.o"; done
    touch -d "2026-01-01 00:00:05" .batch_done
    touch -d "2026-01-01 00:00:10" lcode.h
    /usr/bin/make -s all
    cat batch.manifest

    {
        echo "=== HOST ACTIVITY 2c_end ($(date -u +%FT%TZ)) ==="
        cat /proc/loadavg
        ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
    } >> "$RES/host_activity.txt" 2>&1
' -- "$WORK" "$RES" "$ELAPSED" >> "$RES/gnu_make_9700x.txt" 2>&1

echo "SUB-GATE 2C 3-HOLD COMPLETE"
