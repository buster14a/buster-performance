#!/usr/bin/env bash
set -euo pipefail
BASE="$HOME/buster-fast-bench/census-5249-warm-stack"
BIN="$BASE/bin"
OUT="$BASE/out/part_b"
SHM="/dev/shm/census_5280"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
LOG="$OUT/part_b_finish.log"
: > "$LOG"

# Fix musl_make config.mak so pre-generated headers don't look for stripped .in templates
cat > "$SHM/musl_make/config.mak" <<EOF
ARCH = x86_64
SUBARCH =
CC = $BIN/cc_stub
AR = true
RANLIB = true
GENH =
GENH_INT =
SHARED_LIBS =
ALL_TOOLS =
EMPTY_LIBS =
CRT_LIBS =
EOF

# Quick dry-run verify
echo "MUSL_MAKE_DRYRUN_LINES $(make -C "$SHM/musl_make" -n lib/libc.a | wc -l)" | tee -a "$LOG"

# 1. Trace REAL upstream musl-1.2.5-Makefile (make -j1 and make -j8)
"$BASE/run_locked.sh" b1_musl_make_j1 120 bash -c "
  cd '$SHM/musl_make'
  rm -rf obj/src obj/compat lib
  strace -f -s 180 -e trace=execve,vfork,clone,clone3,pipe2,dup2,wait4,waitid,setpgid,rt_sigprocmask,ppoll,pselect6 -o '$OUT/strace_musl_make_j1.txt' \
    make -j1 lib/libc.a >/dev/null 2>&1
  python3 '$BASE/parse_strace_b.py' '$OUT/strace_musl_make_j1.txt' 'cc_stub'
" | tee -a "$LOG"

"$BASE/run_locked.sh" b1_musl_make_j8 120 bash -c "
  cd '$SHM/musl_make'
  rm -rf obj/src obj/compat lib
  strace -f -s 180 -e trace=execve,vfork,clone,clone3,pipe2,dup2,wait4,waitid,setpgid,rt_sigprocmask,ppoll,pselect6 -o '$OUT/strace_musl_make_j8.txt' \
    make -j8 lib/libc.a >/dev/null 2>&1
  python3 '$BASE/parse_strace_b.py' '$OUT/strace_musl_make_j8.txt' 'cc_stub'
" | tee -a "$LOG"

# 2. Trace REAL buster (CMake Ninja Multi-Config: ninja -j1 and ninja -j8 building buster-ld + buster-ldc!)
"$BASE/run_locked.sh" b1_buster_ninja 180 bash -c "
  set -euo pipefail
  rm -rf '$SHM/buster_ninja'
  cmake -S '$BASE/src' -B '$SHM/buster_ninja' -G 'Ninja Multi-Config' -DCMAKE_C_COMPILER='$CLANG' >/dev/null 2>&1
  strace -f -s 180 -e trace=execve,vfork,clone,clone3,pipe2,dup2,wait4,waitid,setpgid,rt_sigprocmask,ppoll,pselect6 -o '$OUT/strace_buster_ninja_j1.txt' \
    ninja -C '$SHM/buster_ninja' -f build-Release.ninja -j1 buster-ld buster-ldc >/dev/null 2>&1
  python3 '$BASE/parse_strace_b.py' '$OUT/strace_buster_ninja_j1.txt' 'clang'
  ninja -C '$SHM/buster_ninja' -f build-Release.ninja -t clean buster-ld buster-ldc >/dev/null 2>&1
  strace -f -s 180 -e trace=execve,vfork,clone,clone3,pipe2,dup2,wait4,waitid,setpgid,rt_sigprocmask,ppoll,pselect6 -o '$OUT/strace_buster_ninja_j8.txt' \
    ninja -C '$SHM/buster_ninja' -f build-Release.ninja -j8 buster-ld buster-ldc >/dev/null 2>&1
  python3 '$BASE/parse_strace_b.py' '$OUT/strace_buster_ninja_j8.txt' 'clang'
" | tee -a "$LOG"

# ============================================================================
# B.2: LD_PRELOAD dynamic linker (ld.so) tax on 1,336 execves, make -j1/-j8, ninja -j1/-j8
# ============================================================================
python3 - <<PYEOF
import os
base = os.path.expanduser("~/buster-fast-bench/census-5249-warm-stack")
shm = "/dev/shm/census_5280"
with open(f"{shm}/cmd_sh_noop_1336.tsv", "w") as f:
    for i in range(1336):
        f.write("/tmp\t/bin/sh\t-c\t:\n")
with open(f"{shm}/cmd_sh_wfcli_1336.tsv", "w") as f:
    for i in range(1336):
        f.write(f"/tmp\t/bin/sh\t-c\t{base}/bin/wf_client_nostdlib -c foo.c -o foo.o\n")
with open(f"{shm}/cmd_glibc_1336.tsv", "w") as f:
    for i in range(1336):
        f.write(f"/tmp\t{base}/bin/wf_client_glibc\t-c\tfoo.c\t-o\tfoo.o\n")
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

# 1,336 x /bin/sh -c ':' (measures pure ld.so + dlsym tax per /bin/sh spawn!)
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

# Real GNU Make -j1 / -j8 AND Ninja -j1 / -j8 over musl targets calling wf_client_nostdlib -> wf_stub_server
cat > "$SHM/musl_make/config_bench.mak" <<EOF
ARCH = x86_64
SUBARCH =
CC = $BIN/wf_client_nostdlib
AR = true
RANLIB = true
GENH =
GENH_INT =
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

rm -rf "$SHM"
echo "PART_B_FINISH_COMPLETE" | tee -a "$LOG"
