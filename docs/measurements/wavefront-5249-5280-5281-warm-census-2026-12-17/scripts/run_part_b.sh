#!/usr/bin/env bash
set -euo pipefail
BASE="$HOME/buster-fast-bench/census-5249-warm-stack"
BIN="$BASE/bin"
OUT="$BASE/out/part_b"
SHM="/dev/shm/census_5280"
CORPUS="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
LUA_SRC="$HOME/buster-fast-bench/census-5321-5287/corpora/lua-5.4.8"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
mkdir -p "$OUT"
rm -rf "$SHM"
mkdir -p "$SHM"

LOG="$OUT/part_b.log"
: > "$LOG"

# Build cc_stub (dynamic & static)
"$BASE/run_locked.sh" b_build_stub 60 bash -c "
  set -euo pipefail
  '$CLANG' -O2 -Wall -Wextra -Werror '$BASE/proto/cc_stub.c' -o '$BIN/cc_stub'
  '$CLANG' -O2 -static -Wall -Wextra -Werror '$BASE/proto/cc_stub.c' -o '$BIN/cc_stub_static'
" | tee -a "$LOG"

# Inspect dynamic imports of /usr/bin/make and /usr/bin/ninja (for POSIX interposition surface)
{
  echo "=== MAKE DYNAMIC SYMBOLS ==="
  nm -D /usr/bin/make | grep -E ' (posix_spawn|fork|vfork|exec|wait|kill|poll|select|pipe|dup|sig)' || true
  echo "=== NINJA DYNAMIC SYMBOLS ==="
  nm -D /usr/bin/ninja | grep -E ' (posix_spawn|fork|vfork|exec|wait|kill|poll|select|pipe|dup|sig)' || true
  echo "=== /bin/sh SYMLINK ==="
  readlink -f /bin/sh
  file "$(readlink -f /bin/sh)"
} > "$OUT/tool_symbols.txt"
cat "$OUT/tool_symbols.txt" | tee -a "$LOG"

# ============================================================================
# B.1: Real strace -f audit on musl, Lua, sqlite3, buster (make -j1/-j8 & ninja -j1/-j8)
# ============================================================================

# --- 1. musl 1.2.5 real Makefile & Ninja ---
mkdir -p "$SHM/musl_make"
for d in src arch crt ldso compat include; do
  ln -s "$CORPUS/libc/musl/$d" "$SHM/musl_make/$d"
done
cp "$CORPUS/provenance/musl-1.2.5-Makefile" "$SHM/musl_make/Makefile"
mkdir -p "$SHM/musl_make/obj/include/bits" "$SHM/musl_make/obj/src/internal"
cp -a "$CORPUS/musl-generated/obj/include/bits/." "$SHM/musl_make/obj/include/bits/"
cp -a "$CORPUS/musl-generated/obj/src/internal/." "$SHM/musl_make/obj/src/internal/"
cat > "$SHM/musl_make/config.mak" <<EOF
ARCH = x86_64
SUBARCH =
CC = $BIN/cc_stub
AR = true
RANLIB = true
SHARED_LIBS =
ALL_TOOLS =
EMPTY_LIBS =
CRT_LIBS =
EOF

# Trace musl make -j1 (real upstream Makefile, all lib/libc.a objects!)
"$BASE/run_locked.sh" b1_trace_musl_make_j1 120 bash -c "
  cd '$SHM/musl_make'
  rm -rf obj/src obj/compat lib
  strace -f -s 180 -e trace=execve,vfork,clone,clone3,pipe2,dup2,wait4,waitid,setpgid,rt_sigprocmask,ppoll,pselect6 -o '$OUT/strace_musl_make_j1.txt' \
    make -j1 lib/libc.a >/dev/null 2>&1
  python3 '$BASE/parse_strace_b.py' '$OUT/strace_musl_make_j1.txt' 'cc_stub'
" | tee -a "$LOG"

# Trace musl make -j8
"$BASE/run_locked.sh" b1_trace_musl_make_j8 120 bash -c "
  cd '$SHM/musl_make'
  rm -rf obj/src obj/compat lib
  strace -f -s 180 -e trace=execve,vfork,clone,clone3,pipe2,dup2,wait4,waitid,setpgid,rt_sigprocmask,ppoll,pselect6 -o '$OUT/strace_musl_make_j8.txt' \
    make -j8 lib/libc.a >/dev/null 2>&1
  python3 '$BASE/parse_strace_b.py' '$OUT/strace_musl_make_j8.txt' 'cc_stub'
" | tee -a "$LOG"

# Also generate real build.ninja for musl 1,336 units and trace ninja -j1 and ninja -j8!
mkdir -p "$SHM/musl_ninja/obj"
python3 - <<PYEOF
import os
man = os.path.expanduser("~/buster-fast-bench/census-5249-warm-stack/manifests/musl_pertu_cold.tsv")
out_ninja = "/dev/shm/census_5280/musl_ninja/build.ninja"
cc = os.path.expanduser("~/buster-fast-bench/census-5249-warm-stack/bin/cc_stub")
with open(man) as f, open(out_ninja, "w") as out:
    out.write(f"cc = {cc}\n")
    out.write("rule compile\n  command = \$cc \$flags -c \$in -o \$out\n\n")
    for idx, line in enumerate(f):
        parts = line.rstrip("\n").split("\t")
        argv = parts[1:]
        # argv[0] is buster-wf-cc, last two are -o OUT, before that -c SRC
        c_idx = argv.index("-c")
        flags = " ".join(argv[1:c_idx])
        src = argv[c_idx + 1]
        base = os.path.basename(src)[:-2]
        out.write(f"build obj/{base}.o: compile {src}\n  flags = {flags}\n")
PYEOF

"$BASE/run_locked.sh" b1_trace_musl_ninja_j1 120 bash -c "
  cd '$SHM/musl_ninja'
  rm -f obj/*.o .ninja_log .ninja_deps
  strace -f -s 180 -e trace=execve,vfork,clone,clone3,pipe2,dup2,wait4,waitid,setpgid,rt_sigprocmask,ppoll,pselect6 -o '$OUT/strace_musl_ninja_j1.txt' \
    ninja -j1 >/dev/null 2>&1
  python3 '$BASE/parse_strace_b.py' '$OUT/strace_musl_ninja_j1.txt' 'cc_stub'
" | tee -a "$LOG"

"$BASE/run_locked.sh" b1_trace_musl_ninja_j8 120 bash -c "
  cd '$SHM/musl_ninja'
  rm -f obj/*.o .ninja_log .ninja_deps
  strace -f -s 180 -e trace=execve,vfork,clone,clone3,pipe2,dup2,wait4,waitid,setpgid,rt_sigprocmask,ppoll,pselect6 -o '$OUT/strace_musl_ninja_j8.txt' \
    ninja -j8 >/dev/null 2>&1
  python3 '$BASE/parse_strace_b.py' '$OUT/strace_musl_ninja_j8.txt' 'cc_stub'
" | tee -a "$LOG"

# --- 2. Lua 5.4.8 real upstream Makefile (both real buster-wf-cc AND cc_stub!) + Ninja ---
mkdir -p "$SHM/lua_make"
cp -a "$LUA_SRC/src/." "$SHM/lua_make/"
"$BASE/run_locked.sh" b1_trace_lua_make_j1 60 bash -c "
  cd '$SHM/lua_make'
  rm -f *.o liblua.a lua luac
  strace -f -s 180 -e trace=execve,vfork,clone,clone3,pipe2,dup2,wait4,waitid,setpgid,rt_sigprocmask,ppoll,pselect6 -o '$OUT/strace_lua_make_j1.txt' \
    make -j1 o CC='$BIN/buster-wf-cc -std=gnu99' SYSCFLAGS='-DLUA_USE_LINUX' >/dev/null 2>&1
  python3 '$BASE/parse_strace_b.py' '$OUT/strace_lua_make_j1.txt' 'buster-wf-cc'
" | tee -a "$LOG"

"$BASE/run_locked.sh" b1_trace_lua_make_j8 60 bash -c "
  cd '$SHM/lua_make'
  rm -f *.o liblua.a lua luac
  strace -f -s 180 -e trace=execve,vfork,clone,clone3,pipe2,dup2,wait4,waitid,setpgid,rt_sigprocmask,ppoll,pselect6 -o '$OUT/strace_lua_make_j8.txt' \
    make -j8 o CC='$BIN/buster-wf-cc -std=gnu99' SYSCFLAGS='-DLUA_USE_LINUX' >/dev/null 2>&1
  python3 '$BASE/parse_strace_b.py' '$OUT/strace_lua_make_j8.txt' 'buster-wf-cc'
" | tee -a "$LOG"

# Also trace Lua top-level `make linux-noreadline` (recursive make!)
"$BASE/run_locked.sh" b1_trace_lua_make_linux_j8 60 bash -c "
  cd '$SHM/lua_make'
  rm -f *.o liblua.a lua luac
  strace -f -s 180 -e trace=execve,vfork,clone,clone3,pipe2,dup2,wait4,waitid,setpgid,rt_sigprocmask,ppoll,pselect6 -o '$OUT/strace_lua_make_rec_j8.txt' \
    make -j8 linux-noreadline CC='$BIN/cc_stub' AR='true' RANLIB='true' >/dev/null 2>&1
  python3 '$BASE/parse_strace_b.py' '$OUT/strace_lua_make_rec_j8.txt' 'cc_stub'
" | tee -a "$LOG"

# Lua Ninja
mkdir -p "$SHM/lua_ninja/obj"
python3 - <<PYEOF
import os
man = os.path.expanduser("~/buster-fast-bench/census-5249-warm-stack/manifests/lua_pertu_cold.tsv")
out_ninja = "/dev/shm/census_5280/lua_ninja/build.ninja"
cc = os.path.expanduser("~/buster-fast-bench/census-5249-warm-stack/bin/buster-wf-cc")
with open(man) as f, open(out_ninja, "w") as out:
    out.write(f"cc = {cc}\n")
    out.write("rule compile\n  command = \$cc -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c \$in -o \$out\n\n")
    for line in f:
        parts = line.rstrip("\n").split("\t")
        argv = parts[1:]
        src = argv[argv.index("-c") + 1]
        base = os.path.basename(src)[:-2]
        out.write(f"build obj/{base}.o: compile {src}\n")
PYEOF
"$BASE/run_locked.sh" b1_trace_lua_ninja_j1 60 bash -c "
  cd '$SHM/lua_ninja'
  rm -f obj/*.o .ninja_log .ninja_deps
  strace -f -s 180 -e trace=execve,vfork,clone,clone3,pipe2,dup2,wait4,waitid,setpgid,rt_sigprocmask,ppoll,pselect6 -o '$OUT/strace_lua_ninja_j1.txt' \
    ninja -j1 >/dev/null 2>&1
  python3 '$BASE/parse_strace_b.py' '$OUT/strace_lua_ninja_j1.txt' 'buster-wf-cc'
" | tee -a "$LOG"

# --- 3. sqlite3 (handwritten Makefile + CMake Unix Makefiles + CMake Ninja) ---
mkdir -p "$SHM/sqlite_make" "$SHM/sqlite_cmake_src"
cat > "$SHM/sqlite_make/Makefile" <<EOF
CC = $BIN/buster-wf-cc
CFLAGS = -w -I$CORPUS/sqlite
all: sqlite3.o shell.o
sqlite3.o: $CORPUS/sqlite/sqlite3.c
	\$(CC) \$(CFLAGS) -c \$< -o \$@
shell.o: $CORPUS/sqlite/shell.c
	\$(CC) \$(CFLAGS) -c \$< -o \$@
EOF
cat > "$SHM/sqlite_cmake_src/CMakeLists.txt" <<EOF
cmake_minimum_required(VERSION 3.20)
project(sqlite3_census C)
add_library(sqlite3_objs OBJECT $CORPUS/sqlite/sqlite3.c $CORPUS/sqlite/shell.c)
target_include_directories(sqlite3_objs PRIVATE $CORPUS/sqlite)
EOF

"$BASE/run_locked.sh" b1_trace_sqlite_all 60 bash -c "
  set -euo pipefail
  cd '$SHM/sqlite_make'
  strace -f -s 180 -e trace=execve,vfork,clone,clone3,pipe2,dup2,wait4,waitid,setpgid,rt_sigprocmask,ppoll,pselect6 -o '$OUT/strace_sqlite_plain_make.txt' \
    make -j1 >/dev/null 2>&1
  python3 '$BASE/parse_strace_b.py' '$OUT/strace_sqlite_plain_make.txt' 'buster-wf-cc'

  cmake -S '$SHM/sqlite_cmake_src' -B '$SHM/sqlite_cmake_make' -G 'Unix Makefiles' -DCMAKE_C_COMPILER='$CLANG' >/dev/null 2>&1
  strace -f -s 180 -e trace=execve,vfork,clone,clone3,pipe2,dup2,wait4,waitid,setpgid,rt_sigprocmask,ppoll,pselect6 -o '$OUT/strace_sqlite_cmake_make.txt' \
    make -C '$SHM/sqlite_cmake_make' -j1 >/dev/null 2>&1
  python3 '$BASE/parse_strace_b.py' '$OUT/strace_sqlite_cmake_make.txt' 'clang'

  cmake -S '$SHM/sqlite_cmake_src' -B '$SHM/sqlite_cmake_ninja' -G Ninja -DCMAKE_C_COMPILER='$CLANG' >/dev/null 2>&1
  strace -f -s 180 -e trace=execve,vfork,clone,clone3,pipe2,dup2,wait4,waitid,setpgid,rt_sigprocmask,ppoll,pselect6 -o '$OUT/strace_sqlite_cmake_ninja.txt' \
    ninja -C '$SHM/sqlite_cmake_ninja' -j1 >/dev/null 2>&1
  python3 '$BASE/parse_strace_b.py' '$OUT/strace_sqlite_cmake_ninja.txt' 'clang'
" | tee -a "$LOG"

# --- 4. buster itself (real CMakeLists.txt with Unix Makefiles AND Ninja!) ---
"$BASE/run_locked.sh" b1_trace_buster 180 bash -c "
  set -euo pipefail
  cmake -S '$BASE/src' -B '$SHM/buster_cmake_make' -G 'Unix Makefiles' -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER='$CLANG' >/dev/null 2>&1
  strace -f -s 180 -e trace=execve,vfork,clone,clone3,pipe2,dup2,wait4,waitid,setpgid,rt_sigprocmask,ppoll,pselect6 -o '$OUT/strace_buster_make_j8.txt' \
    make -C '$SHM/buster_cmake_make' -j8 buster-ld buster-ldc >/dev/null 2>&1
  python3 '$BASE/parse_strace_b.py' '$OUT/strace_buster_make_j8.txt' 'clang'

  cmake -S '$BASE/src' -B '$SHM/buster_cmake_ninja' -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER='$CLANG' >/dev/null 2>&1
  strace -f -s 180 -e trace=execve,vfork,clone,clone3,pipe2,dup2,wait4,waitid,setpgid,rt_sigprocmask,ppoll,pselect6 -o '$OUT/strace_buster_ninja_j8.txt' \
    ninja -C '$SHM/buster_cmake_ninja' -j8 buster-ld buster-ldc >/dev/null 2>&1
  python3 '$BASE/parse_strace_b.py' '$OUT/strace_buster_ninja_j8.txt' 'clang'
" | tee -a "$LOG"

# ============================================================================
# B.2: LD_PRELOAD dynamic linker (ld.so) tax on 1,336 execves, make -j1/-j8, ninja -j1/-j8
# ============================================================================

# Generate 1,336-cmd lists for /bin/sh -c ':', /bin/sh -c 'wf_client_nostdlib', wf_client_glibc (dynamic), and wf_client_nostdlib (static)
python3 - <<PYEOF
import os
base = os.path.expanduser("~/buster-fast-bench/census-5249-warm-stack")
shm = "/dev/shm/census_5280"
with open(f"{shm}/cmd_sh_noop_1336.tsv", "w") as f:
    for i in range(1336):
        f.write(f"/tmp\t/bin/sh\t-c\t:\n")
with open(f"{shm}/cmd_sh_wfcli_1336.tsv", "w") as f:
    for i in range(1336):
        f.write(f"/tmp\t/bin/sh\t-c\t{base}/bin/wf_client_nostdlib -c foo.c -o foo.o\n")
with open(f"{shm}/cmd_glibc_1336.tsv", "w") as f:
    for i in range(1336):
        f.write(f"/tmp\t{base}/bin/wf_client_glibc\t-c\tfoo.c\t-o\tfoo.o\n")
with open(f"{shm}/cmd_nostd_1336.tsv", "w") as f:
    for i in range(1336):
        f.write(f"/tmp\t{base}/bin/wf_client_nostdlib\t-c\tfoo.c\t-o\tfoo.o\n")
PYEOF

run_preload_micro() {
  local tag="$1" cpus="$2" jobs="$3" preload="$4" cmdfile="$5" needs_srv="$6"
  "$BASE/run_locked.sh" "b2_${tag}" 120 bash -c "
    set -euo pipefail
    SPID=''
    READY='/dev/shm/census_b2_ready_$$.txt'
    SOCK='@wf_b2_${tag}_$$'
    trap '[ -n \"\$SPID\" ] && kill -TERM \$SPID 2>/dev/null || true; [ -n \"\$SPID\" ] && wait \$SPID 2>/dev/null || true; rm -f \"\$READY\"' EXIT
    if [ '$needs_srv' = '1' ]; then
      rm -f \"\$READY\"
      '$BIN/wf_stub_server' --sock \"\$SOCK\" --workers '$jobs' --cpus '$cpus' --ready \"\$READY\" &
      SPID=\$!
      for i in \$(seq 1 200); do [ -f \"\$READY\" ] && break; sleep 0.01; done
      export WF_SOCK=\"\$SOCK\"
    fi
    if [ -n '$preload' ]; then export LD_PRELOAD='$preload'; else unset LD_PRELOAD; fi
    '$BIN/jobrunner' --cmd-file '$cmdfile' -j '$jobs' --cpus '$cpus' --warmup 1 --reps 5 --label '${tag}'
    python3 '$BASE/perf_wrap.py' '$cpus' '${tag}_perf' '$OUT/perf_${tag}.json' \
      '$BIN/jobrunner' --cmd-file '$cmdfile' -j '$jobs' --cpus '$cpus' --warmup 0 --reps 1 --label '${tag}_p'
  " | tee -a "$LOG"
}

NOOP_SO="$BIN/libnoop_preload.so"
DLSYM_SO="$BIN/libdlsym_preload.so"

# 1,336 x /bin/sh -c ':' (measures exact ld.so tax per /bin/sh spawn!)
run_preload_micro "b2_1c_sh_noop_none"  "2"   1 ""          "$SHM/cmd_sh_noop_1336.tsv" 0
run_preload_micro "b2_1c_sh_noop_lib"   "2"   1 "$NOOP_SO"  "$SHM/cmd_sh_noop_1336.tsv" 0
run_preload_micro "b2_1c_sh_noop_dlsym" "2"   1 "$DLSYM_SO" "$SHM/cmd_sh_noop_1336.tsv" 0
run_preload_micro "b2_8c_sh_noop_none"  "0-7" 8 ""          "$SHM/cmd_sh_noop_1336.tsv" 0
run_preload_micro "b2_8c_sh_noop_lib"   "0-7" 8 "$NOOP_SO"  "$SHM/cmd_sh_noop_1336.tsv" 0
run_preload_micro "b2_8c_sh_noop_dlsym" "0-7" 8 "$DLSYM_SO" "$SHM/cmd_sh_noop_1336.tsv" 0

# 1,336 x dynamic wf_client_glibc (shows ld.so tax on dynamic child process)
run_preload_micro "b2_1c_glibc_none"    "2"   1 ""          "$SHM/cmd_glibc_1336.tsv" 1
run_preload_micro "b2_1c_glibc_lib"     "2"   1 "$NOOP_SO"  "$SHM/cmd_glibc_1336.tsv" 1
run_preload_micro "b2_1c_glibc_dlsym"   "2"   1 "$DLSYM_SO" "$SHM/cmd_glibc_1336.tsv" 1

# 1,336 x /bin/sh -c 'wf_client_nostdlib' (what Ninja / shell-wrapped Make pays!)
run_preload_micro "b2_1c_sh_wfcli_none"  "2"   1 ""          "$SHM/cmd_sh_wfcli_1336.tsv" 1
run_preload_micro "b2_1c_sh_wfcli_dlsym" "2"   1 "$DLSYM_SO" "$SHM/cmd_sh_wfcli_1336.tsv" 1
run_preload_micro "b2_8c_sh_wfcli_none"  "0-7" 8 ""          "$SHM/cmd_sh_wfcli_1336.tsv" 1
run_preload_micro "b2_8c_sh_wfcli_dlsym" "0-7" 8 "$DLSYM_SO" "$SHM/cmd_sh_wfcli_1336.tsv" 1

# Real GNU Make -j1 / -j8 AND Ninja -j1 / -j8 over 1,336 musl targets calling wf_client_nostdlib -> wf_stub_server
# (cleanly isolates Make/Ninja + spawn + LD_PRELOAD overhead without compile variance!)
cat > "$SHM/musl_make/config_bench.mak" <<EOF
ARCH = x86_64
SUBARCH =
CC = $BIN/wf_client_nostdlib
AR = true
RANLIB = true
SHARED_LIBS =
ALL_TOOLS =
EMPTY_LIBS =
CRT_LIBS =
EOF

python3 - <<PYEOF
import os
man = os.path.expanduser("~/buster-fast-bench/census-5249-warm-stack/manifests/musl_pertu_cold.tsv")
out_ninja = "/dev/shm/census_5280/musl_ninja/build_wfcli.ninja"
cc = os.path.expanduser("~/buster-fast-bench/census-5249-warm-stack/bin/wf_client_nostdlib")
with open(man) as f, open(out_ninja, "w") as out:
    out.write(f"cc = {cc}\n")
    out.write("rule compile\n  command = \$cc \$flags -c \$in -o \$out\n\n")
    for line in f:
        parts = line.rstrip("\n").split("\t")
        argv = parts[1:]
        c_idx = argv.index("-c")
        flags = " ".join(argv[1:c_idx])
        src = argv[c_idx + 1]
        base = os.path.basename(src)[:-2]
        out.write(f"build obj/{base}.o: compile {src}\n  flags = {flags}\n")
PYEOF

run_buildtool_preload() {
  local tag="$1" cpus="$2" jobs="$3" preload="$4" tool="$5"
  "$BASE/run_locked.sh" "b2_${tag}" 120 bash -c "
    set -euo pipefail
    READY='/dev/shm/census_b2bt_ready_$$.txt'
    SOCK='@wf_b2bt_${tag}_$$'
    rm -f \"\$READY\"
    '$BIN/wf_stub_server' --sock \"\$SOCK\" --workers '$jobs' --cpus '$cpus' --ready \"\$READY\" &
    SPID=\$!
    trap 'kill -TERM \$SPID 2>/dev/null || true; wait \$SPID 2>/dev/null || true; rm -f \"\$READY\"' EXIT
    for i in \$(seq 1 200); do [ -f \"\$READY\" ] && break; sleep 0.01; done
    export WF_SOCK=\"\$SOCK\"
    if [ '$tool' = 'make' ]; then
      cp '$SHM/musl_make/config_bench.mak' '$SHM/musl_make/config.mak'
      python3 '$BASE/bench_buildtool_b2.py' make '$cpus' '$jobs' '${preload:-NONE}' '${tag}'
      rm -rf '$SHM/musl_make/obj/src' '$SHM/musl_make/obj/compat' '$SHM/musl_make/lib'
      if [ -n '$preload' ]; then export LD_PRELOAD='$preload'; else unset LD_PRELOAD; fi
      python3 '$BASE/perf_wrap.py' '$cpus' '${tag}_perf' '$OUT/perf_${tag}.json' \
        taskset -c '$cpus' make -C '$SHM/musl_make' -s -j'$jobs' lib/libc.a
    else
      python3 '$BASE/bench_buildtool_b2.py' ninja '$cpus' '$jobs' '${preload:-NONE}' '${tag}'
      rm -rf '$SHM/musl_ninja/obj' '$SHM/musl_ninja/.ninja_log' '$SHM/musl_ninja/.ninja_deps' && mkdir -p '$SHM/musl_ninja/obj'
      if [ -n '$preload' ]; then export LD_PRELOAD='$preload'; else unset LD_PRELOAD; fi
      python3 '$BASE/perf_wrap.py' '$cpus' '${tag}_perf' '$OUT/perf_${tag}.json' \
        taskset -c '$cpus' ninja -C '$SHM/musl_ninja' -f build_wfcli.ninja -j'$jobs' --quiet
    fi
  " | tee -a "$LOG"
}

run_buildtool_preload "b2_make_j1_none"   "2"   1 ""          "make"
run_buildtool_preload "b2_make_j1_noop"   "2"   1 "$NOOP_SO"  "make"
run_buildtool_preload "b2_make_j1_dlsym"  "2"   1 "$DLSYM_SO" "make"
run_buildtool_preload "b2_make_j8_none"   "0-7" 8 ""          "make"
run_buildtool_preload "b2_make_j8_noop"   "0-7" 8 "$NOOP_SO"  "make"
run_buildtool_preload "b2_make_j8_dlsym"  "0-7" 8 "$DLSYM_SO" "make"

run_buildtool_preload "b2_ninja_j1_none"  "2"   1 ""          "ninja"
run_buildtool_preload "b2_ninja_j1_noop"  "2"   1 "$NOOP_SO"  "ninja"
run_buildtool_preload "b2_ninja_j1_dlsym" "2"   1 "$DLSYM_SO" "ninja"
run_buildtool_preload "b2_ninja_j8_none"  "0-7" 8 ""          "ninja"
run_buildtool_preload "b2_ninja_j8_noop"  "0-7" 8 "$NOOP_SO"  "ninja"
run_buildtool_preload "b2_ninja_j8_dlsym" "0-7" 8 "$DLSYM_SO" "ninja"

# Clean up big strace files in SHM (keep strace summaries + excerpts)
rm -rf "$SHM"
echo "PART_B_COMPLETE" | tee -a "$LOG"
