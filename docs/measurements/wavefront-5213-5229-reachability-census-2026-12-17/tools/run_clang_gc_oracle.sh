#!/usr/bin/env bash
set -euo pipefail
source "$HOME/buster-fast-bench/census-5213-5229/scripts/common.sh"

mkdir -p "$ROOT/p5229" "$ROOT/out/clang_gc"
summary="$ROOT/p5229/clang_gc_oracle.txt"
: > "$summary"

summarize_gc() {
    local label="$1"
    local gc_log="$2"
    shift 2
    python3 - "$label" "$gc_log" "$@" <<'PY' | tee -a "$summary"
import re, subprocess, sys
label, gc_log, objs = sys.argv[1], sys.argv[2], sys.argv[3:]
sec_sizes = {}
sec_bind = {}
tot_cnt = tot_bytes = ext_cnt = ext_bytes = 0
for o in objs:
    out_s = subprocess.check_output(["readelf", "-SW", o], text=True)
    idx_to_sec = {}
    for line in out_s.splitlines():
        m = re.match(r"\s*\[\s*(\d+)\]\s+(\.text\.[^\s]+)\s+PROGBITS\s+[0-9a-f]+\s+[0-9a-f]+\s+([0-9a-f]+)", line)
        if m:
            idx, sname, sz = int(m.group(1)), m.group(2), int(m.group(3), 16)
            idx_to_sec[idx] = sname
            sec_sizes[(o, sname)] = sz
            sec_bind[(o, sname)] = "LOCAL"
            tot_cnt += 1
            tot_bytes += sz
    out_sym = subprocess.check_output(["readelf", "-sW", o], text=True)
    for line in out_sym.splitlines():
        parts = line.split()
        if len(parts) >= 8 and parts[3] == "FUNC" and parts[6].isdigit():
            sh = int(parts[6])
            if sh in idx_to_sec and parts[4] in ("GLOBAL", "WEAK"):
                sec_bind[(o, idx_to_sec[sh])] = parts[4]
for k, sz in sec_sizes.items():
    if sec_bind.get(k) != "LOCAL":
        ext_cnt += 1
        ext_bytes += sz
gc_cnt = gc_bytes = gc_ext_cnt = gc_ext_bytes = gc_loc_cnt = gc_loc_bytes = 0
gc_ext_names = []
with open(gc_log) as f:
    for line in f:
        m = re.search(r"removing unused section '(\.text\.[^']+)' in file '([^']+)'", line)
        if m:
            sname, fname = m.group(1), m.group(2)
            key = (fname, sname) if (fname, sname) in sec_sizes else None
            if key is None:
                for (o, s) in sec_sizes:
                    if s == sname and (o == fname or o.endswith("/" + fname)):
                        key = (o, s)
                        break
            if key is not None:
                sz = sec_sizes[key]
                gc_cnt += 1
                gc_bytes += sz
                if sec_bind.get(key) != "LOCAL":
                    gc_ext_cnt += 1
                    gc_ext_bytes += sz
                    gc_ext_names.append((sz, sname[6:]))
                else:
                    gc_loc_cnt += 1
                    gc_loc_bytes += sz
gc_ext_names.sort(reverse=True)
print(f"=== CLANG --gc-sections ORACLE [{label}] ===")
print(f"  ALL_FNS: total={tot_cnt} ({tot_bytes}B) | removed={gc_cnt} ({(100*gc_cnt/tot_cnt if tot_cnt else 0):.2f}%) text_B={gc_bytes} ({(100*gc_bytes/tot_bytes if tot_bytes else 0):.2f}%)")
print(f"  EXT_ONLY: total={ext_cnt} ({ext_bytes}B) | removed_ext={gc_ext_cnt} ({(100*gc_ext_cnt/ext_cnt if ext_cnt else 0):.2f}% of ext, {(100*gc_ext_cnt/tot_cnt if tot_cnt else 0):.2f}% of all) text_B={gc_ext_bytes} ({(100*gc_ext_bytes/ext_bytes if ext_bytes else 0):.2f}% of ext, {(100*gc_ext_bytes/tot_bytes if tot_bytes else 0):.2f}% of all)")
print(f"  LOC_REMOVED: cnt={gc_loc_cnt} text_B={gc_loc_bytes}")
print("  top removed EXT:", ", ".join(f"{n}({sz}B)" for sz, n in gc_ext_names[:10]))
PY
}

# 1. sqlite3 + shell (default)
odir="$ROOT/out/clang_gc/sqlite3_shell"
rm -rf "$odir" && mkdir -p "$odir"
for name in sqlite3 shell; do
    source "$ROOT/scripts/workloads.sh"
    EXCLUSIVE_TITLE="Clang GC compile $name" run_locked "$CLANG" -O0 -w -ffunction-sections -fdata-sections -c "${args[@]}" -o "$odir/$name.o"
done
EXCLUSIVE_TITLE="Clang GC link sqlite3+shell" run_locked "$CLANG" -no-pie -Wl,--gc-sections,--print-gc-sections "$odir/sqlite3.o" "$odir/shell.o" -lpthread -ldl -lm -o "$odir/sqlite3_exe" 2>"$ROOT/p5229/clang_gc_sqlite3_shell.log"
summarize_gc "sqlite3+shell" "$ROOT/p5229/clang_gc_sqlite3_shell.log" "$odir/sqlite3.o" "$odir/shell.o"

# 2. sqlite3 + shell (nolib)
odir="$ROOT/out/clang_gc/sqlite3_shell_nolib"
rm -rf "$odir" && mkdir -p "$odir"
for name in sqlite3_nolib shell_nolib; do
    source "$ROOT/scripts/workloads.sh"
    EXCLUSIVE_TITLE="Clang GC compile $name" run_locked "$CLANG" -O0 -w -ffunction-sections -fdata-sections -c "${args[@]}" -o "$odir/$name.o"
done
EXCLUSIVE_TITLE="Clang GC link sqlite3+shell nolib" run_locked "$CLANG" -no-pie -Wl,--gc-sections,--print-gc-sections "$odir/sqlite3_nolib.o" "$odir/shell_nolib.o" -lm -o "$odir/sqlite3_nolib_exe" 2>"$ROOT/p5229/clang_gc_sqlite3_shell_nolib.log"
summarize_gc "sqlite3+shell_nolib" "$ROOT/p5229/clang_gc_sqlite3_shell_nolib.log" "$odir/sqlite3_nolib.o" "$odir/shell_nolib.o"

# 3. lua33
odir="$ROOT/out/clang_gc/lua33"
rm -rf "$odir" && mkdir -p "$odir"
name=lua33
source "$ROOT/scripts/workloads.sh"
flags=() files=()
for a in "${args[@]}"; do if [[ "$a" == -* ]]; then flags+=("$a"); else files+=("$a"); fi; done
EXCLUSIVE_TITLE="Clang GC compile lua33" run_locked bash -ec '
    clang="$1"; odir="$2"; shift 2
    flags=(); while [[ "$1" != "--" ]]; do flags+=("$1"); shift; done; shift
    for f in "$@"; do
        b=$(basename "$f" .c)
        "$clang" -O0 -w -ffunction-sections -fdata-sections "${flags[@]}" -c "$f" -o "$odir/$b.o"
    done
' -- "$CLANG" "$odir" "${flags[@]}" -- "${files[@]}"
EXCLUSIVE_TITLE="Clang GC link lua33" run_locked "$CLANG" -no-pie -Wl,--gc-sections,--print-gc-sections "$odir/"*.o -lm -ldl -o "$odir/lua_exe" 2>"$ROOT/p5229/clang_gc_lua33.log"
summarize_gc "lua33" "$ROOT/p5229/clang_gc_lua33.log" "$odir/"*.o

# 4-6. radbin, lnk, raddbg
b3=("$ROOT/out/stock_objs/blake3/b3_sse2.o" "$ROOT/out/stock_objs/blake3/b3_sse41.o" "$ROOT/out/stock_objs/blake3/b3_avx2.o" "$ROOT/out/stock_objs/blake3/b3_avx512.o")
for name in radbin lnk raddbg; do
    odir="$ROOT/out/clang_gc/$name"
    rm -rf "$odir" && mkdir -p "$odir"
    source "$ROOT/scripts/workloads.sh"
    EXCLUSIVE_TITLE="Clang GC compile $name" run_locked bash -ec 'cd "$1"; shift; exec "$@"' -- "$wdir" "$CLANG" -O0 -w -ffunction-sections -fdata-sections -c "${args[@]}" -o "$odir/$name.o"
    extra_libs=(-latomic -lpthread -lm -lrt -ldl)
    if [[ "$name" == "raddbg" ]]; then
        extra_libs+=(-lX11 -lXext -lXfixes -lXrandr -lGL -lEGL -lfreetype)
    fi
    EXCLUSIVE_TITLE="Clang GC link $name" run_locked "$CLANG" -no-pie -Wl,--gc-sections,--print-gc-sections "$odir/$name.o" "${b3[@]}" "${extra_libs[@]}" -o "$odir/${name}_exe" 2>"$ROOT/p5229/clang_gc_${name}.log"
    summarize_gc "$name" "$ROOT/p5229/clang_gc_${name}.log" "$odir/$name.o"
done
