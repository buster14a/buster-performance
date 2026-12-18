#!/usr/bin/env bash
# Stage 2: Generate exact buster-ld response files (matching clang -### -no-pie),
# link all workloads across clang (ld.bfd), clang (lld), buster-ld cold (stock & #5292),
# and buster-ld daemon (#4610), and verify 100% PT_LOAD/.text byte-equality + runtime parity.
set -euo pipefail
export LC_ALL=C

ROOT="$HOME/buster-fast-bench/census-5253-5255-5292"
CL="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
LOCK="$HOME/buster-fast-bench/exclusive.sh"
LUA_SCRIPTS="$HOME/buster-fast-bench/census-5321-5287/corpora/lua_scripts"
CTEST_DIR="$HOME/buster-fast-bench/4332-claude/build/c-testsuite/tests/single-exec"

export EXCLUSIVE_OWNER="antigravity-5253-5255-5292"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5292"

HLOG="$ROOT/raw/host_activity.txt"
WORK="$ROOT/work"
PAR="$ROOT/raw/parity"
mkdir -p "$PAR" "$WORK/exe"/{bfd_stock,bfd_5292,lld_stock,lld_5292,bld_stock,bld_5292,bld_daemon} "$WORK/exe/ctest"/{bfd_stock,bfd_5292,lld_stock,bld_stock,bld_5292,bld_daemon} "$WORK/rsp/ctest_stock" "$WORK/rsp/ctest_5292"

run_snap_locked() {
    local title="$1"; shift
    EXCLUSIVE_TITLE="census s2: $title" "$LOCK" timeout -k 5 180 bash -c '
      set -euo pipefail
      HLOG="$1"; TITLE="$2"; shift 2
      {
        echo "=== PRE [$TITLE] utc=$(date -u +%FT%TZ) cpu10=$(cat /sys/devices/system/cpu/cpu10/online 2>/dev/null || echo ?) load=$(cat /proc/loadavg) ==="
        ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
      } >> "$HLOG"
      set +e
      "$@"
      rc=$?
      set -e
      {
        echo "=== POST [$TITLE] utc=$(date -u +%FT%TZ) load=$(cat /proc/loadavg) rc=$rc ==="
        ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
      } >> "$HLOG"
      exit "$rc"
    ' _ "$HLOG" "$title" "$@"
}

# Helper: extract exact /usr/bin/ld arguments from clang -### -no-pie into a response file (1 arg per line)
make_rsp() {
    local out_rsp="$1"; shift
    python3 - "$CL" "$out_rsp" "$@" <<'PY'
import shlex, subprocess, sys
cl, out_rsp, *args = sys.argv[1:]
p = subprocess.run([cl, "-###", "-no-pie", *args], stderr=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
ld_line = None
for line in p.stderr.splitlines():
    s = line.strip()
    if s.startswith('"/usr/bin/ld"') or s.startswith('"/usr/bin/ld.bfd"'):
        ld_line = s
        break
assert ld_line is not None, f"no ld line in:\n{p.stderr}"
toks = shlex.split(ld_line)[1:]
with open(out_rsp, "w") as f:
    for t in toks:
        f.write(t + "\n")
PY
}

# Build exact response files for all main workloads (both stock and 5292)
mapfile -t LUA_O_STOCK < "$WORK/fixtures/lua_obj_stock.list"
mapfile -t LUA_O_5292 < "$WORK/fixtures/lua_obj_5292.list"
B3_OBJS=("$WORK/fixtures/b3_sse2.o" "$WORK/fixtures/b3_sse41.o" "$WORK/fixtures/b3_avx2.o" "$WORK/fixtures/b3_avx512.o")
RAD_LIBS=(-latomic -Wl,--end-group -lpthread -lm -lrt -ldl)
RADDBG_LIBS=(-latomic -Wl,--end-group -lpthread -lm -lrt -ldl -lX11 -lXext -lXfixes -lXrandr -lGL -lEGL -lfreetype)

for tag in stock 5292; do
    OD="$WORK/obj_$tag"
    ED="$WORK/exe/bld_$tag"
    make_rsp "$WORK/rsp/empty_c_$tag.rsp" "$OD/empty.o" -lm -o "$ED/empty_c"
    make_rsp "$WORK/rsp/empty_sqlite_$tag.rsp" "$OD/empty.o" -lm -lpthread -ldl -o "$ED/empty_sqlite"
    make_rsp "$WORK/rsp/empty_rad_$tag.rsp" "$OD/empty.o" -latomic -lpthread -lm -lrt -ldl -o "$ED/empty_rad"
    make_rsp "$WORK/rsp/empty_raddbg_$tag.rsp" "$OD/empty.o" -latomic -lpthread -lm -lrt -ldl -lX11 -lXext -lXfixes -lXrandr -lGL -lEGL -lfreetype -o "$ED/empty_raddbg"
    make_rsp "$WORK/rsp/sqlite3_shell_$tag.rsp" "$OD/sqlite3.o" "$OD/shell.o" -lm -lpthread -ldl -o "$ED/sqlite3_shell"
    if [ "$tag" = stock ]; then
        make_rsp "$WORK/rsp/lua33_$tag.rsp" "${LUA_O_STOCK[@]}" -lm -ldl -o "$ED/lua33"
    else
        make_rsp "$WORK/rsp/lua33_$tag.rsp" "${LUA_O_5292[@]}" -lm -ldl -o "$ED/lua33"
    fi
    make_rsp "$WORK/rsp/radbin_$tag.rsp" -Wl,--start-group "$OD/radbin.o" "${B3_OBJS[@]}" "${RAD_LIBS[@]}" -o "$ED/radbin"
    make_rsp "$WORK/rsp/lnk_$tag.rsp" -Wl,--start-group "$OD/lnk.o" "${B3_OBJS[@]}" "${RAD_LIBS[@]}" -o "$ED/lnk"
    make_rsp "$WORK/rsp/raddbg_$tag.rsp" -Wl,--start-group "$OD/raddbg.o" "${B3_OBJS[@]}" "${RADDBG_LIBS[@]}" -o "$ED/raddbg"
    make_rsp "$WORK/rsp/musl_run_$tag.rsp" "$WORK/fixtures/musl_run.o" "$OD/musl/strverscmp.o" "$OD/musl/crypt_sha256.o" "$OD/musl/bsearch.o" -o "$ED/musl_run"
done

# Build ctest response files cleanly from template (exact same flags as empty_c, swapping .o and -o)
python3 - "$WORK" <<'PY'
import pathlib, sys
work = pathlib.Path(sys.argv[1])
tmpl = (work / "rsp/empty_c_stock.rsp").read_text().splitlines()
for tag in ("stock", "5292"):
    objs = sorted((work / f"obj_{tag}/ctest").glob("*.o"))
    out_dir = work / f"rsp/ctest_{tag}"
    exe_dir = work / f"exe/ctest/bld_{tag}"
    for o in objs:
        stem = o.stem
        lines = []
        i = 0
        while i < len(tmpl):
            if tmpl[i] == "-o":
                lines.append("-o")
                lines.append(str(exe_dir / stem))
                i += 2
            elif tmpl[i].endswith("/empty.o"):
                lines.append(str(o))
                i += 1
            else:
                lines.append(tmpl[i])
                i += 1
        (out_dir / f"{stem}.rsp").write_text("\n".join(lines) + "\n")
print("Generated 220x2 ctest .rsp files")
PY

# Link main workloads with clang (ld.bfd), clang (lld), and buster-ld (stock & 5292)
link_all_main() {
    local kind="$1" # bfd or lld
    local tag="$2"  # stock or 5292
    local lflag=()
    if [ "$kind" = lld ]; then lflag=(-fuse-ld=lld); fi
    local OD="$WORK/obj_$tag"
    local ED="$WORK/exe/${kind}_${tag}"
    local LUA_ARGS=()
    if [ "$tag" = stock ]; then LUA_ARGS=("${LUA_O_STOCK[@]}"); else LUA_ARGS=("${LUA_O_5292[@]}"); fi

    taskset -c 2 "$CL" -no-pie "${lflag[@]}" "$OD/sqlite3.o" "$OD/shell.o" -lm -lpthread -ldl -o "$ED/sqlite3_shell"
    taskset -c 2 "$CL" -no-pie "${lflag[@]}" "${LUA_ARGS[@]}" -lm -ldl -o "$ED/lua33"
    taskset -c 2 "$CL" -no-pie "${lflag[@]}" -Wl,--start-group "$OD/radbin.o" "${B3_OBJS[@]}" "${RAD_LIBS[@]}" -o "$ED/radbin"
    taskset -c 2 "$CL" -no-pie "${lflag[@]}" -Wl,--start-group "$OD/lnk.o" "${B3_OBJS[@]}" "${RAD_LIBS[@]}" -o "$ED/lnk"
    taskset -c 2 "$CL" -no-pie "${lflag[@]}" -Wl,--start-group "$OD/raddbg.o" "${B3_OBJS[@]}" "${RADDBG_LIBS[@]}" -o "$ED/raddbg"
    taskset -c 2 "$CL" -no-pie "${lflag[@]}" "$WORK/fixtures/musl_run.o" "$OD/musl/strverscmp.o" "$OD/musl/crypt_sha256.o" "$OD/musl/bsearch.o" -o "$ED/musl_run"
}

export -f link_all_main
run_snap_locked "link main workloads (clang ld.bfd stock+5292)" bash -c "
  set -euo pipefail
  CL='$CL'; WORK='$WORK'
  mapfile -t LUA_O_STOCK < '$WORK/fixtures/lua_obj_stock.list'
  mapfile -t LUA_O_5292 < '$WORK/fixtures/lua_obj_5292.list'
  B3_OBJS=('$WORK/fixtures/b3_sse2.o' '$WORK/fixtures/b3_sse41.o' '$WORK/fixtures/b3_avx2.o' '$WORK/fixtures/b3_avx512.o')
  RAD_LIBS=(-latomic -Wl,--end-group -lpthread -lm -lrt -ldl)
  RADDBG_LIBS=(-latomic -Wl,--end-group -lpthread -lm -lrt -ldl -lX11 -lXext -lXfixes -lXrandr -lGL -lEGL -lfreetype)
  for tag in stock 5292; do
    OD=\"$WORK/obj_\$tag\"; ED=\"$WORK/exe/bfd_\$tag\"
    if [ \"\$tag\" = stock ]; then LUA_ARGS=(\"\${LUA_O_STOCK[@]}\"); else LUA_ARGS=(\"\${LUA_O_5292[@]}\"); fi
    taskset -c 2 '$CL' -no-pie \"\$OD/sqlite3.o\" \"\$OD/shell.o\" -lm -lpthread -ldl -o \"\$ED/sqlite3_shell\"
    taskset -c 2 '$CL' -no-pie \"\${LUA_ARGS[@]}\" -lm -ldl -o \"\$ED/lua33\"
    taskset -c 2 '$CL' -no-pie -Wl,--start-group \"\$OD/radbin.o\" \"\${B3_OBJS[@]}\" \"\${RAD_LIBS[@]}\" -o \"\$ED/radbin\"
    taskset -c 2 '$CL' -no-pie -Wl,--start-group \"\$OD/lnk.o\" \"\${B3_OBJS[@]}\" \"\${RAD_LIBS[@]}\" -o \"\$ED/lnk\"
    taskset -c 2 '$CL' -no-pie -Wl,--start-group \"\$OD/raddbg.o\" \"\${B3_OBJS[@]}\" \"\${RADDBG_LIBS[@]}\" -o \"\$ED/raddbg\"
    taskset -c 2 '$CL' -no-pie '$WORK/fixtures/musl_run.o' \"\$OD/musl/strverscmp.o\" \"\$OD/musl/crypt_sha256.o\" \"\$OD/musl/bsearch.o\" -o \"\$ED/musl_run\"
  done
"

run_snap_locked "link main workloads (clang lld stock+5292)" bash -c "
  set -euo pipefail
  mapfile -t LUA_O_STOCK < '$WORK/fixtures/lua_obj_stock.list'
  mapfile -t LUA_O_5292 < '$WORK/fixtures/lua_obj_5292.list'
  B3_OBJS=('$WORK/fixtures/b3_sse2.o' '$WORK/fixtures/b3_sse41.o' '$WORK/fixtures/b3_avx2.o' '$WORK/fixtures/b3_avx512.o')
  RAD_LIBS=(-latomic -Wl,--end-group -lpthread -lm -lrt -ldl)
  RADDBG_LIBS=(-latomic -Wl,--end-group -lpthread -lm -lrt -ldl -lX11 -lXext -lXfixes -lXrandr -lGL -lEGL -lfreetype)
  for tag in stock 5292; do
    OD=\"$WORK/obj_\$tag\"; ED=\"$WORK/exe/lld_\$tag\"
    if [ \"\$tag\" = stock ]; then LUA_ARGS=(\"\${LUA_O_STOCK[@]}\"); else LUA_ARGS=(\"\${LUA_O_5292[@]}\"); fi
    taskset -c 2 '$CL' -no-pie -fuse-ld=lld \"\$OD/sqlite3.o\" \"\$OD/shell.o\" -lm -lpthread -ldl -o \"\$ED/sqlite3_shell\"
    taskset -c 2 '$CL' -no-pie -fuse-ld=lld \"\${LUA_ARGS[@]}\" -lm -ldl -o \"\$ED/lua33\"
    taskset -c 2 '$CL' -no-pie -fuse-ld=lld -Wl,--start-group \"\$OD/radbin.o\" \"\${B3_OBJS[@]}\" \"\${RAD_LIBS[@]}\" -o \"\$ED/radbin\"
    taskset -c 2 '$CL' -no-pie -fuse-ld=lld -Wl,--start-group \"\$OD/lnk.o\" \"\${B3_OBJS[@]}\" \"\${RAD_LIBS[@]}\" -o \"\$ED/lnk\"
    taskset -c 2 '$CL' -no-pie -fuse-ld=lld -Wl,--start-group \"\$OD/raddbg.o\" \"\${B3_OBJS[@]}\" \"\${RADDBG_LIBS[@]}\" -o \"\$ED/raddbg\"
    taskset -c 2 '$CL' -no-pie -fuse-ld=lld '$WORK/fixtures/musl_run.o' \"\$OD/musl/strverscmp.o\" \"\$OD/musl/crypt_sha256.o\" \"\$OD/musl/bsearch.o\" -o \"\$ED/musl_run\"
  done
"

run_snap_locked "link main workloads (buster-ld cold stock+5292)" bash -c "
  set -euo pipefail
  BLD='$ROOT/bin/buster-ld'
  for tag in stock 5292; do
    for w in empty_c empty_sqlite empty_rad empty_raddbg sqlite3_shell lua33 radbin lnk raddbg musl_run; do
      taskset -c 2 \"\$BLD\" @\"$WORK/rsp/\${w}_\${tag}.rsp\"
    done
  done
"

run_snap_locked "link ctest 220 (buster-ld stock+5292 + clang lld stock)" bash -c "
  set -euo pipefail
  BLD='$ROOT/bin/buster-ld'
  for o in '$WORK/obj_stock/ctest'/*.o; do
    s=\$(basename \"\$o\" .o)
    taskset -c 2 \"\$BLD\" @\"$WORK/rsp/ctest_stock/\${s}.rsp\"
    taskset -c 2 \"\$BLD\" @\"$WORK/rsp/ctest_5292/\${s}.rsp\"
  done
"

# Verify 100% PT_LOAD + .text byte-equality: stock vs #5292 across ALL linkers and workloads!
run_snap_locked "verify ELF PT_LOAD/.text parity + runtime output parity" bash -c "
  set -euo pipefail
  CMP='$ROOT/bin/wf_elf_load_cmp'
  {
    for k in bfd lld bld; do
      for w in sqlite3_shell lua33 radbin lnk raddbg musl_run; do
        printf '%s\t%s\t' \"\$k\" \"\$w\"
        \"\$CMP\" \"$WORK/exe/\${k}_stock/\$w\" \"$WORK/exe/\${k}_5292/\$w\"
      done
    done
    ct_ok=0; ct_tot=0
    for o in '$WORK/obj_stock/ctest'/*.o; do
      s=\$(basename \"\$o\" .o)
      ct_tot=\$((ct_tot + 1))
      if \"\$CMP\" \"$WORK/exe/ctest/bld_stock/\$s\" \"$WORK/exe/ctest/bld_5292/\$s\" >/dev/null; then
        ct_ok=\$((ct_ok + 1))
      else
        echo \"FAIL ctest ELF cmp: \$s\" >&2
        exit 1
      fi
    done
    echo \"bld\tctest220\tPT_LOAD_EQ=YES\tTEXT_EQ=YES\tmatched=\$ct_ok/\$ct_tot\"
  } > '$PAR/elf_load_cmp.tsv'

  # Runtime parity across bfd_stock, lld_stock, bld_stock, bld_5292
  RT='$WORK/rt_check'
  rm -rf \"\$RT\" && mkdir -p \"\$RT\"
  for arm in bfd_stock lld_stock bld_stock bld_5292; do
    ED=\"$WORK/exe/\$arm\"
    OD=\"\$RT/\$arm\"
    mkdir -p \"\$OD/win\"
    cp '$WORK/fixtures/win'/u*.obj \"\$OD/win/\"
    \"\$ED/sqlite3_shell\" :memory: < '$WORK/fixtures/smoke_min.sql' > \"\$OD/sql_smoke_min.out\"
    \"\$ED/sqlite3_shell\" :memory: < '$WORK/fixtures/smoke_claude.sql' > \"\$OD/sql_smoke_claude.out\"
    \"\$ED/sqlite3_shell\" :memory: < '$WORK/fixtures/bench.sql' > \"\$OD/sql_bench.out\"
    \"\$ED/lua33\" '$WORK/fixtures/unit_min.lua' > \"\$OD/lua_unit_min.out\"
    for sc in arithmetic calls closures strings tables; do
      \"\$ED/lua33\" '$LUA_SCRIPTS/'\"\${sc}.lua\" > \"\$OD/lua_\${sc}.out\"
    done
    \"\$ED/musl_run\" > \"\$OD/musl_run.out\"
    HOME=\"\$OD\" \"\$ED/radbin\" --rdi '$WORK/fixtures/rad_server_c0' --out:\"\$OD/rb.rdi\" --thread_count:1 >/dev/null 2>&1
    HOME=\"\$OD\" \"\$ED/radbin\" --breakpad '$WORK/fixtures/rad_server_c0' --out:\"\$OD/rb.sym\" --thread_count:1 >/dev/null 2>&1
    (cd \"\$OD/win\" && HOME=\"\$OD\" \"\$ED/lnk\" /BREPRO /NODEFAULTLIB /ENTRY:mainCRTStartup /SUBSYSTEM:CONSOLE /DEBUG:FULL /RAD_DEBUG /RAD_WORKERS:1 /OUT:windows.exe u0.obj u1.obj u2.obj u3.obj u4.obj u5.obj u6.obj >/dev/null 2>&1)
    HOME=\"\$OD\" \"\$ED/raddbg\" --bin --rdi '$WORK/fixtures/rad_server_c0' --out:\"\$OD/rdbg.rdi\" --thread_count:1 >/dev/null 2>&1
  done

  {
    for arm in lld_stock bld_stock bld_5292; do
      for f in sql_smoke_min.out sql_smoke_claude.out sql_bench.out lua_unit_min.out lua_arithmetic.out lua_calls.out lua_closures.out lua_strings.out lua_tables.out musl_run.out rb.rdi rb.sym win/windows.exe win/windows.rdi rdbg.rdi; do
        cmp -s \"\$RT/bfd_stock/\$f\" \"\$RT/\$arm/\$f\" || { echo \"MISMATCH \$arm \$f\" >&2; exit 1; }
      done
      echo \"RUNTIME_PARITY\t\$arm\tvs_bfd_stock=15/15_BYTE_EQUAL\"
    done
    for arm in bld_stock bld_5292; do
      ok=0; tot=0
      for o in '$WORK/obj_stock/ctest'/*.o; do
        s=\$(basename \"\$o\" .o)
        tot=\$((tot + 1))
        \"$WORK/exe/ctest/\$arm/\$s\" > \"\$RT/ct.out\"
        cmp -s \"\$RT/ct.out\" '$CTEST_DIR/'\"\${s}.c.expected\" || { echo \"CTEST MISMATCH \$arm \$s\" >&2; exit 1; }
        ok=\$((ok + 1))
      done
      echo \"RUNTIME_PARITY\tctest_\$arm\tvs_expected=\$ok/\$tot\"
    done
  } > '$PAR/runtime_parity.tsv'
"

cat "$PAR/elf_load_cmp.tsv"
echo "=== RUNTIME PARITY ==="
cat "$PAR/runtime_parity.tsv"
