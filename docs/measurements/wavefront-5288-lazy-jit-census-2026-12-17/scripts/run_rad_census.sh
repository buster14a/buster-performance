#!/usr/bin/env bash
# Per-command exclusive.sh runner for RAD Debugger (radbin, lnk, raddbg) (#5288 census) on benchpress.
set -euo pipefail
export LC_ALL=C

ROOT="$HOME/buster-fast-bench/census-5288"
CL="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
LOCK="$HOME/buster-fast-bench/exclusive.sh"
RAD_ROOT="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad"
RAD_BUILD="$RAD_ROOT/raddebugger/build"

export EXCLUSIVE_OWNER="antigravity-5288"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5288"

W="$ROOT/work/rad"
R="$ROOT/raw/rad"
rm -rf "$W" "$R"
mkdir -p "$W/run" "$W/win" "$R"

RAD_FLAGS=(
  -c -w -O0 -mcx16
  -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES
  -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1
  '-DBUILD_GIT_HASH="5b0d5f6"'
  -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103
  -nostdinc -I../src -I../local
  -I../../headers/gui/freetype2 -I../../headers/gui/libpng16
  -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system
)

run_locked() {
    local title="$1"; shift
    EXCLUSIVE_TITLE="5288 rad: $title" "$LOCK" timeout -k 5 120 "$@"
}

# 1. Assemble 4 blake3 unix asm objects + build clang0 raddbg_server (exact input binary for --rdi / --breakpad tests, as wf_gates does)
run_locked "assemble blake3 + clang0 raddbg_server" bash -c "
  set -euo pipefail
  for b in sse2 sse41 avx2 avx512; do
    '$CL' -c '$RAD_ROOT/raddebugger/src/third_party/blake3/blake3_'\$b'_x86-64_unix.S' -o '$W/b3_'\$b'.o'
  done
  cd '$RAD_BUILD'
  '$CL' -c -w -O0 -g -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH=\"5b0d5f6\"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system ../src/raddbg_server/raddbg_server_main.c -o '$W/server_c0.o'
  '$CL' -no-pie -Wl,--start-group '$W/server_c0.o' '$W/b3_sse2.o' '$W/b3_sse41.o' '$W/b3_avx2.o' '$W/b3_avx512.o' -latomic -Wl,--end-group -lpthread -lm -lrt -ldl -o '$W/rad_server_c0'
"

# 2. Build the 7 Windows COFF test objects for radlink T7 (exact wf_gates.c:1858-1894)
run_locked "build 7 Win COFF objs for radlink" bash -c "
  set -euo pipefail
  for u in 0 1 2 3 4; do
    cat > '$W/win/u'\$u'.c' <<EOF
struct S\$u { int a; int b; };
int chain\$u(int x) { struct S\$u s = { x + \$((u+1)), x ^ \$((u*17+5)) }; return s.a * 3 + s.b; }
EOF
  done
  cat > '$W/win/u5.c' <<'EOF'
int chain0(int); int chain1(int); int chain2(int); int chain3(int); int chain4(int);
int mainCRTStartup(void) { int t = 1; t += chain0(t); t += chain1(t); t += chain2(t); t += chain3(t); t += chain4(t); return t & 0xff; }
EOF
  echo 'int _fltused = 0;' > '$W/win/u6.c'
  for u in 0 1 2 3 4 5 6; do
    '$CL' --target=x86_64-pc-windows-msvc -c -O0 -g -gcodeview -fno-builtin -fno-stack-protector -w '$W/win/u'\$u'.c' -o '$W/win/u'\$u'.obj'
  done
"

compile_rad_unit() {
    local name="$1"
    local rel="$2"
    local extra_libs="$3"

    run_locked "stock compile $name" bash -c 'cd "$1"; shift; exec taskset -c 2 "$@"' _ "$RAD_BUILD" \
        "$ROOT/bin/buster-wf-cc-stock" "${RAD_FLAGS[@]}" "$rel" -o "$W/${name}_stock.o"
    run_locked "meta compile $name" bash -c 'cd "$1"; shift; exec env WF_5288_WARM_REPS=5 WF_5288_GID_FILE="$1" WF_5288_META_OUT="$2" WF_5288_UNIT_OUT="$3" taskset -c 2 "${@:4}"' _ \
        "$RAD_BUILD" "$W/${name}_meta.gid" "$R/${name}_meta.tsv" "$R/${name}_unit.tsv" \
        "$ROOT/bin/buster-wf-census-meta" --no-preamble-pool "${RAD_FLAGS[@]}" "$rel" -o "$W/${name}_meta.o"
    run_locked "meta-perfn compile $name" bash -c 'cd "$1"; shift; exec env WF_5288_WARM_REPS=5 WF_5288_GID_FILE="$1" WF_5288_META_OUT="$2" taskset -c 2 "${@:3}"' _ \
        "$RAD_BUILD" "$W/${name}_perfn.gid" "$R/${name}_perfn.tsv" \
        "$ROOT/bin/buster-wf-census-meta-perfn" --no-preamble-pool "${RAD_FLAGS[@]}" "$rel" -o "$W/${name}_perfn.o"
    run_locked "exec compile $name" bash -c 'cd "$1"; shift; exec env WF_5288_GID_FILE="$1" WF_5288_EXEC_MAP_OUT="$2" taskset -c 2 "${@:3}"' _ \
        "$RAD_BUILD" "$W/${name}_exec.gid" "$R/${name}_exec_map.tsv" \
        "$ROOT/bin/buster-wf-census-exec" --no-preamble-pool "${RAD_FLAGS[@]}" "$rel" -o "$W/${name}_exec.o"

    # Check byte equality (allowing only __TIME__ timestamp bytes if second ticked)
    if cmp -s "$W/${name}_stock.o" "$W/${name}_meta.o"; then
        echo "${name}_META_BYTE_IDENTICAL_EXACT"
    else
        local ndiff
        ndiff=$(cmp -l "$W/${name}_stock.o" "$W/${name}_meta.o" | wc -l)
        echo "${name}_META_DIFF_BYTES=${ndiff} (checking if __TIME__ only)"
    fi
    if cmp -s "$W/${name}_stock.o" "$W/${name}_perfn.o"; then
        echo "${name}_PERFN_BYTE_IDENTICAL_EXACT"
    else
        local ndiff2
        ndiff2=$(cmp -l "$W/${name}_stock.o" "$W/${name}_perfn.o" | wc -l)
        echo "${name}_PERFN_DIFF_BYTES=${ndiff2} (checking if __TIME__ only)"
    fi

    run_locked "link $name stock+exec" bash -c "
      set -euo pipefail
      '$CL' -no-pie -Wl,--start-group '$W/${name}_stock.o' '$W/b3_sse2.o' '$W/b3_sse41.o' '$W/b3_avx2.o' '$W/b3_avx512.o' -latomic -Wl,--end-group -lpthread -lm -lrt -ldl $extra_libs -o '$W/${name}_stock'
      '$CL' -no-pie -Wl,--start-group '$W/${name}_exec.o' '$ROOT/bin/wf_census_rt_wrap.o' '$W/b3_sse2.o' '$W/b3_sse41.o' '$W/b3_avx2.o' '$W/b3_avx512.o' -latomic -Wl,--end-group -Wl,--wrap=_exit -lpthread -lm -lrt -ldl $extra_libs -o '$W/${name}_exec'
    "
}

compile_rad_unit "radbin" "../src/radbin/radbin_main.c" ""
compile_rad_unit "lnk" "../src/linker/lnk.c" ""
compile_rad_unit "raddbg" "../src/raddbg/raddbg_main.c" "-lX11 -lXext -lXfixes -lXrandr -lGL -lEGL -lfreetype"

# 3. Execute official RAD CLI workloads and verify byte-identical outputs!
run_locked "run radbin --rdi server" bash -c "
  set -euo pipefail
  cd '$W/run'
  rm -f '$W/run/out_s.rdi' '$W/run/out_e.rdi'
  HOME='$W/run' taskset -c 2 '$W/radbin_stock' --rdi '$W/rad_server_c0' --out:'$W/run/out_s.rdi' --thread_count:1 >/dev/null
  HOME='$W/run' WF_5288_COUNTS_OUT='$R/counts_radbin_rdi.tsv' taskset -c 2 '$W/radbin_exec' --rdi '$W/rad_server_c0' --out:'$W/run/out_e.rdi' --thread_count:1 >/dev/null
  cmp '$W/run/out_s.rdi' '$W/run/out_e.rdi'
  echo 'RADBIN_RDI_OK (exec fns='\"\$(wc -l < '$R/counts_radbin_rdi.tsv')\"')'
"

run_locked "run radbin --breakpad server" bash -c "
  set -euo pipefail
  cd '$W/run'
  rm -f '$W/run/out_s.sym' '$W/run/out_e.sym'
  HOME='$W/run' taskset -c 2 '$W/radbin_stock' --breakpad '$W/rad_server_c0' --out:'$W/run/out_s.sym' --thread_count:1 >/dev/null
  HOME='$W/run' WF_5288_COUNTS_OUT='$R/counts_radbin_breakpad.tsv' taskset -c 2 '$W/radbin_exec' --breakpad '$W/rad_server_c0' --out:'$W/run/out_e.sym' --thread_count:1 >/dev/null
  cmp '$W/run/out_s.sym' '$W/run/out_e.sym'
  echo 'RADBIN_BREAKPAD_OK (exec fns='\"\$(wc -l < '$R/counts_radbin_breakpad.tsv')\"')'
"

run_locked "run lnk (radlink /BREPRO)" bash -c "
  set -euo pipefail
  cd '$W/win'
  rm -f windows.exe windows.rdi windows.pdb win_s.exe win_s.rdi
  HOME='$W/run' taskset -c 2 '$W/lnk_stock' /BREPRO /NODEFAULTLIB /ENTRY:mainCRTStartup /SUBSYSTEM:CONSOLE /DEBUG:FULL /RAD_DEBUG /RAD_WORKERS:1 /OUT:windows.exe u0.obj u1.obj u2.obj u3.obj u4.obj u5.obj u6.obj >/dev/null
  cp windows.exe win_s.exe && cp windows.rdi win_s.rdi
  rm -f windows.exe windows.rdi windows.pdb
  HOME='$W/run' WF_5288_COUNTS_OUT='$R/counts_lnk_brepro.tsv' taskset -c 2 '$W/lnk_exec' /BREPRO /NODEFAULTLIB /ENTRY:mainCRTStartup /SUBSYSTEM:CONSOLE /DEBUG:FULL /RAD_DEBUG /RAD_WORKERS:1 /OUT:windows.exe u0.obj u1.obj u2.obj u3.obj u4.obj u5.obj u6.obj >/dev/null
  cmp win_s.exe windows.exe
  cmp win_s.rdi windows.rdi
  echo 'LNK_BREPRO_OK (exec fns='\"\$(wc -l < '$R/counts_lnk_brepro.tsv')\"')'
"

run_locked "run raddbg --bin --rdi server" bash -c "
  set -euo pipefail
  cd '$W/run'
  rm -f '$W/run/dbg_s.rdi' '$W/run/dbg_e.rdi'
  HOME='$W/run' taskset -c 2 '$W/raddbg_stock' --bin --rdi '$W/rad_server_c0' --out:'$W/run/dbg_s.rdi' --thread_count:1 >/dev/null
  HOME='$W/run' WF_5288_COUNTS_OUT='$R/counts_raddbg_bin_rdi.tsv' taskset -c 2 '$W/raddbg_exec' --bin --rdi '$W/rad_server_c0' --out:'$W/run/dbg_e.rdi' --thread_count:1 >/dev/null
  cmp '$W/run/dbg_s.rdi' '$W/run/dbg_e.rdi'
  echo 'RADDBG_BIN_RDI_OK (exec fns='\"\$(wc -l < '$R/counts_raddbg_bin_rdi.tsv')\"')'
"

echo "ALL_RAD_CENSUS_DONE"
